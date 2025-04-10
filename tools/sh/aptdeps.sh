#!/usr/bin/bash

echo "BEGET: python virtual environment activated: $VIRTUAL_ENV"


BUILD_DIR="$BIN_DIR/__build"
SITE_PKGS_DIR="$PY_SITE_PKGS/beget"
PKG_DIR="$BUILD_DIR/src/beget"

if [[ -d "$BUILD_DIR" ]]; then
    # if we build with -e (editable) flag, the build dir will be newer than the source files
    # otherwise, the site-packages dir will be newer

    # check_for_newer "$BUILD_DIR"
    check_for_newer_build -s "$SITE_PKGS_DIR"
else
    warn "no build dir found at $BUILD_DIR, if this is not a fresh install, then there may be a problem locating the build dir"
fi

# if [[ "$CANCEL_BUILD" -eq 1 ]]; then
#     if [[ "$FORCE_BUILD" -eq 1 ]]; then
#         warn "force build flag set, continuing build"
#     else
#         fatal "build dir is newer than source files, aborting install_libs until source files are updated.\nremove $BUILD_DIR/build_time or use -f to force a rebuild."
#     fi
# fi


verbose "removing existing beget package"
pip3 uninstall -y beget

packages=("beget" "beget_ui" "beget_pi")

if [[ -d "$BUILD_DIR" ]]; then
    verbose "removing existing build dir $BUILD_DIR"
    rm -rf "$BUILD_DIR"
fi

mkdir -p "$PKG_DIR"
touch "$BUILD_DIR/setup.py"
touch "$BUILD_DIR/requirements.txt"
touch "$PKG_DIR/__init__.py"


install_aptdeps() {
    if [[ -z "$1" ]]; then
        deps_file="$(cwd)/aptdeps"
    else
        deps_file=$(realpath "$1")
    fi

    if [[ ! -f "$deps_file" ]]; then
        error "no aptdeps file found at $deps_file"
        return
    fi
    
    info "processing aptdeps file: $deps_file"
    echo "loading apt dependencies"
    apt_deps_list="$(cat "$deps_file")"

    if [[ -z "$apt_deps_list" ]]; then
        error "no apt dependencies found in $deps_file"
        return
    fi
    
    apt_deps=""

    for  dep in $apt_deps_list; do
        if [[ "$dep" =~ ^# ]]; then
            # skip comments
            continue
        fi
        echo "found apt dependency: $dep"
        apt_deps="$apt_deps $dep"
    done

    info "installing apt deps: $apt_deps"
    sudo apt-get install -y "$apt_deps"
}

for pkg in "${packages[@]}"; do
    info "processing $pkg"
    pkg_path="$CWD/$pkg"
    depsfile="$pkg_path/aptdeps"
    if [ -f "$depsfile" ]; then
        echo "loading apt dependencies"
        apt_deps_list="$(cat "$depsfile")"
        apt_deps=""

        for  dep in $apt_deps_list; do
            if [[ "$dep" =~ ^# ]]; then
                # skip comments
                continue
            fi
            echo "installing apt dependency $dep"
            apt_deps="$apt_deps $dep"
        done

        info "installing apt deps: $apt_deps"
        sudo apt-get install -y "$apt_deps"
    else
        verbose "no aptdeps file found at $depsfile"
    fi

    verbose "merging package $pkg into build dir $BUILD_DIR"

    cp -r "$pkg_path/src/" "$BUILD_DIR"

    verbose "adding pip dependencies to requirements.txt"
    cat "$pkg_path/pipdeps"
    cat "$pkg_path/pipdeps" >> "$BUILD_DIR/requirements.txt"

    stamp_build_time "$pkg_path"
done

verbose creating setup.py for beget package

cat << EOF > "$BUILD_DIR/setup.py"
from setuptools import setup, find_packages, find_namespace_packages

setup(name='beget',
    version='0.1',
    description='Begotten core library',
    url='https://begottenmedia.com',
    author='tye',
    author_email='tye@begottenmedia.com',
    license='MIT',
)
EOF


info installing beget package

"$PY_BIN/pip3" install -r "$BUILD_DIR/requirements.txt" "$BUILD_DIR"

verbose "updating build time"
stamp_build_time "$BUILD_DIR"
stamp_build_time "$SITE_PKGS_DIR"