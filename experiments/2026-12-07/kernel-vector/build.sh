#!/bin/sh
# Builds kernel_vector.elf with the ps2dev toolchain's container, the image Project Emotion pins.
set -eu
here=$(cd "$(dirname "$0")" && pwd)
image=ps2dev/ps2dev@sha256:abd456bc9490505f0409e8b4c26dcdf89b0e5ae45e2bbb9c0f9a91e1b4902aff
mkdir -p "$here/build"
docker run --rm --user "$(id -u):$(id -g)" --volume "$here:/work" --workdir /work "$image" sh -c \
    "mips64r5900el-ps2-elf-gcc -O2 -G0 -Wall -D_EE -I\$PS2SDK/ee/include -I\$PS2SDK/common/include \
     -T\$PS2SDK/ee/startup/linkfile -L\$PS2SDK/ee/lib -Wl,-zmax-page-size=128 kernel_vector.c \
     -o build/kernel_vector.elf -lkernel && mips64r5900el-ps2-elf-objdump -d build/kernel_vector.elf \
     | grep -A9 '<own_handler>:\|<renew_line>:\|<call>:'"
