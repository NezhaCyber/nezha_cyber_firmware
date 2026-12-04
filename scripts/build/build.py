from pathlib import Path
import csv
import os
from SCons.Script import Import, COMMAND_LINE_TARGETS

# Import PlatformIO's SCons environment
Import("env")
senv = env  # avoid shadowing with the action's 'env' parameter

# Optional: keep your extra flag
senv.Append(CXXFLAGS=["-Wno-conversion-null"])

# ---- Detect MCU and map bootloader offsets ----
board_config = senv.BoardConfig()
mcu = (board_config.get("build.mcu") or senv.get("BOARD_MCU") or "").lower()

BOOT_OFFSETS = {
    "esp32":   0x1000,  # ESP32
    "esp32s3": 0x0000,  # ESP32-S3
    "esp32c5": 0x2000,  # ESP32-C5
    "esp32c6": 0x0000,  # ESP32-C6
    "esp32p4": 0x2000,  # ESP32-P4
}
boot_offset = BOOT_OFFSETS.get(mcu, 0x0000)  # safe fallback

# Default offsets (adjust if your partitions.csv uses custom addresses)
PART_TABLE_OFFSET = 0x8000
APP_OFFSET        = 0x10000

# Paths
build_dir = Path(senv.subst("$BUILD_DIR"))
proj_dir  = Path(senv.subst("$PROJECT_DIR"))
pioenv    = senv.subst("${PIOENV}")

boot_bin = build_dir / "bootloader.bin"
part_bin = build_dir / "partitions.bin"
app_bin  = build_dir / "firmware.bin"

out_bin  = proj_dir / f"NezhaCyber-{pioenv}.bin"

# Esptool from PlatformIO + Python executable
esptool_pkg = senv.PioPlatform().get_package_dir("tool-esptoolpy")
esptool_py  = str(Path(esptool_pkg) / "esptool")
python_exe  = senv.get("PYTHONEXE", "python")

chip_arg = mcu if mcu else "esp32"


# ---------------------------------------------------------------------------
# Backfill $ESP32_APP_OFFSET for `-t upload -t nobuild`
#
# The pioarduino platform only derives the application offset from the partition
# table inside load_partitions(), which runs while compiling. A nobuild upload
# skips that stage, so $ESP32_APP_OFFSET stays unset and esptool receives the
# firmware filename with no address in front of it:
#   "Must be pairs of an address and the binary filename to write there."
# Re-derive the same offset from the environment's own partition CSV; boards
# whose app row has no explicit offset keep the platform default.
# ---------------------------------------------------------------------------
def _partition_app_offset():
    """Return the explicit offset of the first ota_0/factory app partition."""
    csv_name = board_config.get("build.partitions") or senv.GetProjectOption(
        "board_build.partitions", default=""
    )
    if not csv_name:
        return None
    table = proj_dir / csv_name
    if not table.exists():
        return None
    try:
        with open(table, newline="") as fp:
            for row in csv.reader(fp):
                if not row or row[0].startswith("#"):
                    continue
                cols = [column.strip() for column in row]
                if len(cols) < 5 or cols[2].lower() not in ("ota_0", "factory"):
                    continue
                return int(cols[3], 0) if cols[3] else None
    except (OSError, ValueError):
        return None
    return None


if {"upload", "nobuild"} & set(COMMAND_LINE_TARGETS):
    _platform_offset = senv.get("ESP32_APP_OFFSET")
    if not _platform_offset or str(_platform_offset) == "None":
        _derived_offset = _partition_app_offset()
        if _derived_offset is not None:
            senv.Replace(ESP32_APP_OFFSET=hex(_derived_offset))


def _merge_bins_callback(target, source, env):
    """
    Merges bootloader + partitions + app into one flashable NezhaCyber-<env>.bin.
    Wired as a post-action on firmware.bin AND as an AlwaysBuild default alias,
    so the merged .bin is produced even when firmware.bin is already up to date
    (incremental rebuild / restored build cache would otherwise yield no .bin).
    Signature must be (target, source, env) so SCons can invoke it.
    """
    # Check files
    missing = [p for p in [boot_bin, part_bin, app_bin] if not p.exists()]
    if missing:
        print("[merge_bin] Missing files, merge aborted:")
        for p in missing:
            print(f" - {p}")
        return

    # Quote paths for Windows safety
    def q(p): return f"\"{p}\""

    # ---- Read partition CSV to get test partition size and ota_0 offset ----
    part_csv_name = board_config.get("build.partitions") or env.GetProjectOption(
        "board_build.partitions", default=""
    )
    part_csv = proj_dir / part_csv_name if part_csv_name else proj_dir / "partitions.csv"
    ota_size = None
    ota0_offset = None
    if part_csv.exists():
        with open(part_csv, newline="") as f:
            reader = csv.reader(f)
            for row in reader:
                if not row or row[0].startswith("#"):
                    continue
                cols = [c.strip() for c in row]
                if len(cols) < 5:
                    continue
                name, ptype, subtype, offset, size = cols[:5]
                subtype = subtype.lower()
                if subtype in ("ota_0", "factory") and ota_size is None:
                    try:
                        ota_size = int(size, 0)
                        ota0_offset = int(offset, 0)
                    except ValueError:
                        pass

    # ---- Firmware size check against test partition ----
    if ota_size:
        fw_size = app_bin.stat().st_size
        percent = (fw_size / ota_size) * 100 if ota_size else 0
        bar_len = 20
        filled = int(bar_len * fw_size / ota_size)
        bar = "=" * filled + " " * (bar_len - filled)
        print(
            f"NEZHA: [{bar}] {percent:.1f}% (used 0x{fw_size:X} bytes of 0x{ota_size:X} of OTA partition)"
        )
        if fw_size > ota_size:
            print("[merge_bin] Error: firmware.bin exceeds OTA partition size")
            env.Exit(1)

        # ---- Flash budget guard (4MB compact tier runs close to the ceiling) ----
        # A build that only just fits silently steals headroom from the next
        # feature, so warn while it is still cheap: NEZHA_FLASH_WARN_PCT tunes the
        # threshold, NEZHA_FLASH_FAIL_PCT (default 100) makes it fatal when desired.
        try:
            warn_pct = float(os.environ.get("NEZHA_FLASH_WARN_PCT", "97.5"))
            fail_pct = float(os.environ.get("NEZHA_FLASH_FAIL_PCT", "100.0"))
        except ValueError:
            warn_pct, fail_pct = 97.5, 100.0
        budget_line = (
            f"{pioenv}: {percent:.1f}% of OTA partition 0x{ota_size:X} "
            f"({ota_size - fw_size:,} B free)"
        )
        summary_path = os.environ.get("GITHUB_STEP_SUMMARY")
        if summary_path:
            try:
                with open(summary_path, "a", encoding="utf-8") as summary:
                    summary.write(f"- `{budget_line}`\n")
            except OSError:
                pass
        if percent >= fail_pct:
            print(
                f"::error title=Flash budget::[flash budget] {budget_line} - at or above the "
                f"{fail_pct:.1f}% limit (NEZHA_FLASH_FAIL_PCT)"
            )
            env.Exit(1)
        elif percent >= warn_pct:
            print(
                f"::warning title=Flash budget::[flash budget] {budget_line} - at or above the "
                f"{warn_pct:.1f}% warning line; reclaim flash or enlarge the partition before "
                f"adding more."
            )

    cmd = " ".join([
        q(python_exe), "-m", "platformio", "pkg", "exec", "-p", q("tool-esptoolpy"), "--", "esptool.py",
        "--chip", chip_arg,
        "merge-bin",
        "--output", q(out_bin),
        hex(boot_offset), q(boot_bin),
        hex(PART_TABLE_OFFSET), q(part_bin),
        hex(APP_OFFSET), q(app_bin),
    ])

    print("[merge_bin] Merging binaries:")
    print(" ", cmd)
    rc = env.Execute(cmd)
    if rc != 0:
        print(f"[merge_bin] Failed with exit code {rc}")
        env.Exit(rc)
    else:
        try:
            size = out_bin.stat().st_size
        except FileNotFoundError:
            size = 0
        print(f"[merge_bin] Success -> {out_bin} ({size} bytes)")
        if ota0_offset:
            if size < (ota0_offset + ota_size):
                print("[Final bin] Valid bin to upload")
            else:
                print(
                    f"[Final bin] Error: bin size 0x{size:X} exceeds ota_0 offset 0x{(ota0_offset+ota_size):X}"
                )
                env.Exit(1)

# Always run after firmware.bin is generated (post-action only fires when it rebuilds)
senv.AddPostAction(str(app_bin), _merge_bins_callback)

# Guarantee the merged .bin exists on every `pio run`, including incremental
# builds where firmware.bin is already up to date (AddPostAction would be skipped).
_merge_alias = senv.Alias(
    "nezha-merge-bin",
    [str(boot_bin), str(part_bin), str(app_bin)],
    _merge_bins_callback,
)
senv.AlwaysBuild(_merge_alias)
senv.Default(_merge_alias)

# Optional manual target: depend on the three binaries and run the same callback
# Wrap it in a lambda so SCons can call it without (target, source, env) if needed.
senv.AddCustomTarget(
    name="build-firmware",
    dependencies=[str(boot_bin), str(part_bin), str(app_bin)],
    actions=[_merge_bins_callback],
    title="Build Firmware (merge)",
    description="Merge bootloader + partitions + app into a single .bin file"
)

# Keep your upload-nobuild helper
senv.AddCustomTarget(
    name="upload-nobuild",
    dependencies=None,
    actions=[f"platformio run -t upload -t nobuild -e {pioenv}"],
    title="Upload Nobuild",
    description="Run upload without rebuilding"
)
