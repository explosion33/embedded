load("@rules_cc//cc:action_names.bzl", "ACTION_NAMES")
load("@rules_cc//cc:cc_binary.bzl", "cc_binary")
load("@rules_cc//cc:find_cc_toolchain.bzl", "find_cc_toolchain", "use_cc_toolchain")
load("@rules_cc//cc/common:cc_common.bzl", "cc_common")
load("//fw/boards:boards.bzl", "get_board")

def _objcopy_binary_impl(ctx):
    cc_toolchain = find_cc_toolchain(ctx)
    feature_configuration = cc_common.configure_features(
        ctx = ctx,
        cc_toolchain = cc_toolchain,
        requested_features = ctx.features,
        unsupported_features = ctx.disabled_features,
    )
    objcopy = cc_common.get_tool_for_action(
        feature_configuration = feature_configuration,
        action_name = ACTION_NAMES.objcopy_embed_data,
    )

    elf = ctx.file.src
    out = ctx.actions.declare_file(ctx.label.name)

    ctx.actions.run(
        executable = objcopy,
        arguments = ["-O", ctx.attr.format, elf.path, out.path],
        inputs = depset(
            direct = [elf],
            transitive = [cc_toolchain.all_files],
        ),
        outputs = [out],
        mnemonic = "Objcopy",
        progress_message = "Converting %{input} to " + ctx.attr.format,
    )

    return [DefaultInfo(files = depset([out]))]

_objcopy_binary = rule(
    implementation = _objcopy_binary_impl,
    doc = "Converts a linked ELF into a flat image using the toolchain's objcopy.",
    attrs = {
        "src": attr.label(
            allow_single_file = True,
            mandatory = True,
            doc = "The linked .elf to convert.",
        ),
        "format": attr.string(
            default = "binary",
            doc = "An objcopy output format, passed to -O.",
        ),
    },
    fragments = ["cpp"],
    toolchains = use_cc_toolchain(),
)

def _platform_transition_impl(settings, attr):
    _ = settings
    return {"//command_line_option:platforms": [str(attr.platform)]}

_platform_transition = transition(
    implementation = _platform_transition_impl,
    inputs = [],
    outputs = ["//command_line_option:platforms"],
)

# Runs the app's runner from the image's own runfiles, so the runner finds the image.
_RUN_SCRIPT = """#!/usr/bin/env bash
set -euo pipefail

if [[ -z "${{RUNFILES_DIR:-}}" ]]; then
    RUNFILES_DIR="$0.runfiles"
fi
if [[ ! -d "$RUNFILES_DIR" ]]; then
    echo "Could not find runfiles at '$RUNFILES_DIR'." >&2
    exit 1
fi
export RUNFILES_DIR

exec "$RUNFILES_DIR/{runner}" \\
    --binary_rlocation "{binary}" \\
    --board "{board}" \\
    --target "{target}" \\
    --flash_address "{flash_address}" \\
    --baud "{baud}" \\
    "$@"
"""

def _fw_image_impl(ctx):
    outs = {}
    for src in ctx.files.srcs:
        out = ctx.actions.declare_file(ctx.label.name + "/" + src.basename)
        ctx.actions.symlink(output = out, target_file = src)
        outs[out.extension] = out

    if "bin" not in outs:
        fail("%s has no .bin in `srcs` to run." % ctx.label)

    run_script = ctx.actions.declare_file(ctx.label.name + ".run.sh")
    ctx.actions.write(
        output = run_script,
        content = _RUN_SCRIPT.format(
            runner = ctx.workspace_name + "/" + ctx.executable._runner.short_path,
            binary = ctx.workspace_name + "/" + outs["bin"].short_path,
            board = ctx.attr.board,
            target = ctx.attr.flash_target,
            flash_address = ctx.attr.flash_address,
            baud = ctx.attr.console_baud,
        ),
        is_executable = True,
    )
    runfiles = ctx.runfiles(files = [outs["bin"]]).merge(ctx.attr._runner[DefaultInfo].default_runfiles)

    return [
        DefaultInfo(
            files = depset(outs.values()),
            executable = run_script,
            runfiles = runfiles,
        ),
        OutputGroupInfo(**{ext: depset([f]) for ext, f in outs.items()}),
    ]

_fw_image = rule(
    implementation = _fw_image_impl,
    doc = "Builds source files for its labeled platform. Running it flashes the .bin to a " +
          "connected device registered as `board` and prints the device's console output.",
    attrs = {
        "srcs": attr.label_list(
            cfg = _platform_transition,
            mandatory = True,
            doc = "The outputs to build for `platform`.",
        ),
        "platform": attr.label(
            mandatory = True,
            doc = "The platform to build `srcs` for.",
        ),
        "board": attr.string(
            mandatory = True,
            doc = "The name of the board, used to find a registered device to run on.",
        ),
        "flash_address": attr.int(
            mandatory = True,
            doc = "The address the flasher writes the .bin to.",
        ),
        "console_baud": attr.int(
            mandatory = True,
            doc = "The baud rate of the board's console.",
        ),
        "flash_target": attr.string(
            mandatory = True,
            doc = "The part name the flasher programs.",
        ),
        "_runner": attr.label(
            default = "//fw/tools:run_app",
            executable = True,
            cfg = "target",
        ),
    },
    executable = True,
)

def cc_fw_app(
        name,
        board,
        srcs = [],
        deps = [],
        target_compatible_with = ["@platforms//os:none"],
        **kwargs):
    """Builds a flashable firmware image. Produces .bin .elf and .map files.

    Running the app flashes it to a connected device registered as its board, see
    //fw/tools:devices, and prints the device's console output.

    Args:
      name: Name of the firmware image.
      board: The board package to build for, defined in //fw/boards/. The board
        package must provide a `:platform` to compile for, startup code, and
        linker script. It must also be listed in //fw/boards:boards.bzl.
      srcs: C/C++/assembly sources.
      deps: cc_library/binary dependencies for this app.
      target_compatible_with: Platforms the .elf and .bin can be built for.
      **kwargs: Args passed through to the underyling binary.
    """
    board_label = native.package_relative_label(board)
    board_info = get_board(board_label.name)
    runtime = board_label.same_package_label("runtime")
    elf_name = name + ".elf"

    cc_binary(
        name = elf_name,
        srcs = srcs,
        deps = deps + [runtime, "//fw/base:newlib_stubs"],
        features = ["generate_linkmap"],
        target_compatible_with = target_compatible_with,
        **kwargs
    )

    _objcopy_binary(
        name = name + ".bin",
        src = ":" + elf_name,
        format = "binary",
        target_compatible_with = target_compatible_with,
    )

    native.filegroup(
        name = name + ".map",
        srcs = [":" + elf_name],
        output_group = "linkmap",
    )

    _fw_image(
        name = name,
        srcs = [
            ":" + elf_name,
            ":" + name + ".bin",
            ":" + name + ".map",
        ],
        platform = board_label.same_package_label("platform"),
        board = board_label.name,
        flash_target = board_info.target,
        flash_address = board_info.flash_address,
        console_baud = board_info.console_baud,
    )
