# Containerised port builds

Every port target is built inside a container so that the toolchain, SDKs and caches are
identical on every machine. All of it is driven by `docker/docker-compose.yml`. You need
Docker with the Compose v2 plugin (`docker compose`, not `docker-compose`), and enough disk
space: the Linux and Windows images are a few gigabytes each and the Android image is over
10 GB.

Run every command from the `docker/` directory.

## Supported services

| Service | Produces | Lands in |
| --- | --- | --- |
| `linux-x64` | `CourageReborn` and `Courage-Reborn-x86_64.AppImage` | `docker/out/linux-x64/` |
| `windows-x64` | `CourageReborn.exe`, the runtime DLLs and `CourageReborn.pdb.debug` | `docker/out/windows-x64/` |
| `windows-x86` | 32 bit `CourageReborn.exe`, the runtime DLLs and `CourageReborn.pdb.debug` | `docker/out/windows-x86/` |
| `macos-cross` | `CourageReborn.app` and the dSYM zip when one is produced | `docker/out/macos-arm64/` |
| `ios-cross` | `CourageReborn-ios-arm64-unsigned.ipa` | `docker/out/ios-arm64/` |
| `android` | the release `.apk` | `docker/out/android/` |

Note that the output directory name does not always match the service name: `macos-cross`
writes to `out/macos-arm64` and `ios-cross` writes to `out/ios-arm64`.

The `switch` service is owned by a different developer and is not part of this set. Do not
rely on it.

## CR_MACOS_SDK_DIR

The Apple targets cross compile against a host directory that is bind mounted read only at
`/opt/mac` inside the container. That directory is never provisioned by this repository, you
have to assemble it yourself from an Xcode installation plus a macOS build of the DirectX
Shader Compiler. Point `CR_MACOS_SDK_DIR` at it.

The required tree is:

```
$CR_MACOS_SDK_DIR/
  MacOSX.sdk/
    usr/include/ffi/
    usr/lib/libffi.tbd
  iPhoneOS.sdk/
    System/Library/SubFrameworks/
  libclang_rt.osx.a
  libclang_rt.ios.a
  dxc-macos/
    include/dxc/
    lib/libdxcompiler.dylib
    lib/libdxil.dylib
```

`CR_MACOS_SDK_DIR` defaults to `/opt/mac` on the host and only matters for `macos-cross` and
`ios-cross`, so the Linux, Windows and Android targets run fine without it. Those two services
check the mount before they do any work and exit immediately, naming every file they could not
find, rather than failing several minutes later with an obscure missing-header error.

## Building

```bash
cd docker
docker compose build linux-x64
docker compose run --rm linux-x64
```

For the two Apple targets, export the SDK directory first:

```bash
cd docker
export CR_MACOS_SDK_DIR=/path/to/apple-sdk-bundle
docker compose build macos-cross
docker compose run --rm macos-cross
```

Substitute any service name from the table above. The `build` step only has to be repeated
when the corresponding `Dockerfile` changes. The `run` step is incremental: ccache, the CPM
source cache, the vcpkg binary cache and the per target CMake build tree all live in named
Docker volumes and survive between runs.

To start a target from scratch, remove its build volume:

```bash
docker volume rm courage-rebirthed_build-linux-x64
```

`docker compose down -v` removes every volume including all the caches, so the next build is
a full rebuild of everything.

## Environment variables

| Variable | Applies to | Default | Meaning |
| --- | --- | --- | --- |
| `CR_MACOS_SDK_DIR` | `macos-cross`, `ios-cross` | `/opt/mac` | Host directory bind mounted at `/opt/mac`. See above. |
| `CR_RUN_NUMBER` | `ios-cross` | empty | When set, it is appended to `CFBundleShortVersionString` and used as `CFBundleVersion` in the packaged app. CI passes the workflow run number. Compose reads it at parse time, so it must be exported before `docker compose run`, not passed with `-e`. |
| `ANDROID_CPUS` | `android` | `14` | CPU quota for the Android container. |
| `ANDROID_MEM` | `android` | `10g` | Memory limit for the Android container. Gradle and the NDK link step are memory hungry. |
| `ANDROID_JOBS` | `android` | `12` | Parallel compile jobs passed to the host tools build and to Gradle as `CR_NATIVE_JOBS`. |
| `ANDROID_CLEAN` | `android` | `0` | Set to `1` to wipe `app/.cxx` and `app/build` before building. |

Set `ANDROID_CPUS` and `ANDROID_MEM` below what your machine actually has, otherwise the
Android build will be killed by the OOM killer rather than failing cleanly.

## Artifacts

Everything ends up under `docker/out/<target>/`, which is bind mounted at `/out` inside the
container and is gitignored. The containers run as root, so the files they write are owned by
root on Linux hosts. Take ownership back with:

```bash
sudo chown -R "$(id -u):$(id -g)" out
```

## CI

`docker-compose.ci.yml` is an override used only by `.github/workflows/port-build.yml`. It
swaps the four cache volumes (ccache, CPM source cache, vcpkg binary cache, Gradle cache) for
bind mounts under `.ci-cache/` at the repository root, because `actions/cache` can see files
in the workspace but cannot see inside named Docker volumes. Local builds should not use it.

```bash
docker compose -f docker-compose.yml -f docker-compose.ci.yml run --rm linux-x64
```

The workflow builds the six targets in parallel on `ubuntu-latest`. The two Apple targets are
dropped from the matrix automatically when the `CR_APPLE_SDK_URL` secret is not configured, so
forks get a green four target build instead of two permanent failures. When the secret is set,
the workflow downloads the bundle, extracts it, checks that every file listed in the tree above
is present, and exports `CR_MACOS_SDK_DIR`.

A pull request builds `linux-x64` only. Add the `Full Build` label to build every target. Pushes to
the default branch always build every target.
