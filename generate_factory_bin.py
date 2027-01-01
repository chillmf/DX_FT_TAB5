"""Post-build hook: merge the bootloader, partition table and application into
a single factory image (``firmware_factory.bin``) that can be written to a
blank flash chip with one ``esptool write_flash 0x0``.
"""

from os.path import join

Import("env")


def _flash_freq(value):
    """Convert a board ``f_flash`` value to esptool's ``--flash_freq`` form.

    Board manifests store the flash clock as a C-style long literal in hertz
    (``"80000000L"``); esptool expects ``"80m"``.  Values already in ``<n>m``
    form, or anything unparseable, are passed through unchanged.
    """
    text = str(value).strip()
    if text.lower().endswith("l"):
        text = text[:-1]
    if text.isdigit():
        return "%dm" % (int(text) // 1000000)
    return text


def generate_factory_bin(source, target, env):
    build_dir = env.subst("$BUILD_DIR")
    app_bin = join(build_dir, "firmware.bin")
    firmware_factory = join(build_dir, "firmware_factory.bin")

    # The platform provisions a dedicated Python environment for esptool and
    # exposes its interpreter as $PYTHONEXE.  sys.executable here is the
    # PlatformIO Core interpreter, which lacks esptool's dependencies.
    python_exe = env.subst("$PYTHONEXE")
    if not python_exe:
        print("[-] Error: $PYTHONEXE is not set; cannot run esptool.")
        return

    # Bootloader, partition table and OTA offset images.  Without them the
    # merged image would have no bootloader or partition table and would not
    # boot, so refuse rather than emit a silently broken factory image.
    flash_images = env.get("FLASH_EXTRA_IMAGES", [])
    if not flash_images:
        print("[-] Error: FLASH_EXTRA_IMAGES is empty; skipping factory image "
              "(no bootloader/partition table).")
        return

    board_config = env.BoardConfig()
    # esptool >= 5 deprecates the underscore forms (merge_bin/--flash_mode);
    # the hyphenated spellings produce a byte-identical image without warnings.
    cmd_args = [
        python_exe,
        "-m", "esptool",
        "--chip", board_config.get("build.mcu", "esp32"),
        "merge-bin",
        "-o", firmware_factory,
        "--flash-mode", board_config.get("build.flash_mode", "qio"),
        "--flash-size", board_config.get("upload.flash_size", "16MB"),
        "--flash-freq", _flash_freq(board_config.get("build.f_flash", "80m")),
    ]

    for offset, image in flash_images:
        cmd_args.extend([env.subst(offset), env.subst(image)])

    cmd_args.extend([env.subst("$ESP32_APP_OFFSET") or "0x10000", app_bin])

    print("[+] Merging binaries into structural factory image...")
    # Wrap cmd_args in an extra list: SCons turns a bare list into one action
    # per element, whereas a list holding a single list becomes one command
    # whose elements are the individual words.  That keeps paths containing
    # spaces intact instead of relying on shell quoting.
    env.Execute([cmd_args])


# Register the hook to trigger automatically post-compilation
env.AddPostAction("$BUILD_DIR/${PROGNAME}.bin", generate_factory_bin)
