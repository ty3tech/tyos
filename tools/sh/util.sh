#!/bin/bash



source "$(dirname "$0")/utils/util.sh"
return 0


# ANSI_START="\e["
# ANSI_NORMAL="0"
# ANSI_BOLD="1"

# ANSI_FG_BLACK="30"
# ANSI_FG_RED="31"
# ANSI_FG_GREEN="32"
# ANSI_FG_YELLOW="33"
# ANSI_FG_BLUE="34"
# ANSI_FG_MAGENTA="35"
# ANSI_FG_CYAN="36"
# ANSI_FG_WHITE="37"
# ANSI_FG_DEFAULT="39"

# ANSI_FG_GRAY=240

# ANSI_END="m"
# ANSI_RESET="\e[0m"


# echo "loading utility functions"


# function try()
# {
#     [[ $- = *e* ]]; SAVED_OPT_E=$?
#     set +e
# }

# function throw()
# {
#     exit $1
# }

# function catch()
# {
#     export ex_code=$?
#     (( $SAVED_OPT_E )) && set +e
#     return $ex_code
# }

# function throwErrors()
# {
#     set -e
# }

# function ignoreErrors()
# {
#     set +e
# }


# SCOPE_CMD=$ENTRY_CMD
# SCOPE_DEPTH=0

# log() {
#     for ((i = 1; i <= SCOPE_DEPTH; i++)); do
#         echo -n "    "
#     done

#     echo $*
# }

# verbose() {
#     if [[ ! -z "$1" ]]; then
#         log -e "\e[3;38;5;240m$1\e[0m"
#     fi
# }

# info() {
#     if [[ ! -z "$1" ]]; then
#         log -e "\e[0;39mINFO: $1\e[0m"
#     fi
# }

# notice() {
#     if [[ ! -z "$1" ]]; then
#         log -e "\e[0;32mNOTICE: $1\e[0m"
#     fi
# }

# warn() {
#     if [[ -z "$1" ]]; then
#         log -e "\e[1;33mWARNING\e[0;33m: unexpected warning occured with no information\e[0m"
#     else
#         log -e "\e[1;33mWARNING\e[0;33m: $1\e[0m"
#     fi
# }

# error() {
#     if [[ -z "$1" ]]; then
#         log -e "\e[1;31mERROR: unexpected error occured with no information\e[0m"
#         # envar EXIT_CODE 2
#     else
#         log -e "\e[1;31mERROR: $1\e[0m"
#     fi

#     # if [[ -n "$SCOPE_CMD" ]]; then
#     #     log "ending current command $SCOPE_CMD with exit code $EXIT_CODE"
#     #     end_cmd
#     # fi
# }

# fatal() {
#     if [[ -n "$2" ]]; then
#         envar EXIT_CODE "$2"
#     else
#         envar EXIT_CODE 1
#     fi

#     if [[ -z "$1" ]]; then
#         envar EXIT_MSG "unexpected fatal error occured with no information"
#     else
#         envar EXIT_MSG "$1"
#     fi
#     log -e "\e[1;35mFATAL: $EXIT_MSG\e[0m"
#     exit "$EXIT_CODE"
# }

# tcd() {
#     log "cd to $1"
#     cd "$1" || error "cannot cd to dir: $1, it does not exist"
# }

# cwd() {
#     if [[ -z "$1" && "$1" == "-s" ]]; then
#         CWD="$(dirname "${BASH_SOURCE[$SCOPE_DEPTH]}")"
#         export CWD
#         echo "$CWD"
#     else
#         CWD=$(realpath "$(pwd)")
#         export CWD
#         echo "$CWD"
#     fi
# }

# # TODO: remove one of these and consolidate...
# envar() {
#     if [[ -z "$1" ]]; then
#         warn "ERROR: env requires a variable name"
#         exit 1
#     fi

#     if [[ -z "$2" ]]; then
#         verbose "VAR: $1=${!1}"
#     else
#         verbose "VAR: $1=$2"
#         export "$1"="$2"
#     fi
# }

# var() {
#     envar "$@"
# }

# run() {
#     log "RUNNING: $*"
#     eval "$*"
# }

# import() {
#     SCOPE_FILE="$1"
#     SCOPE_DIR=$(dirname "$SCOPE_FILE")
#     SCOPE_CMD=$(basename "$SCOPE_FILE")
#     tcd "$SCOPE_DIR"
#     CWD="$SCOPE_DIR"
#     export CWD
#     verbose "IMPORT: $SCOPE_FILE"

    
#     export SCOPE_CMD
#     export SCOPE_DIR
#     export SCOPE_FILE

#     source "$*"
# }

# begin_cmd() {
#     # SCOPE_DEPTH=$((SCOPE_DEPTH + 1))
#     # SCOPE_CMD="$*"
#     # export SCOPE_CMD
#     # CWD=$(cwd)
#     # export CWD

#     SCOPE_DEPTH=$((SCOPE_DEPTH + 1))

#     if [[ -z "$SCOPE_STACK" ]]; then
#         SCOPE_STACK=("$SCOPE_CMD")
#     else
#         SCOPE_STACK+=("$SCOPE_FILE")
#     fi

#     if [[ -z "$SCOPE_CMD" ]]; then
#         SCOPE_FILE="$1"
#         SCOPE_DIR=$(dirname "$SCOPE_FILE")
#         SCOPE_CMD=$(basename "$SCOPE_FILE")
#         info "begin_cmd without import, SCOPE_CMD set to: $SCOPE_CMD"
#     else
#         info "begin_cmd with import, SCOPE_CMD set to: $SCOPE_CMD"
#     fi

#     verbose "BEGIN_CMD: $SCOPE_CMD at SCOPE_DEPTH $SCOPE_DEPTH"
#     verbose "  [SCOPE_DEPTH]: $SCOPE_DEPTH"
#     verbose "  [CWD]: $CWD"
#     verbose "  [SCOPE_FILE]: $SCOPE_FILE"
#     verbose "  [SCOPE_DIR]: $SCOPE_DIR"
# }

# end_cmd() {
#     if [[ -z "$EXIT_CODE" ]]; then
#         EXIT_CODE=0
#     fi

#     log "END_CMD: $SCOPE_CMD at SCOPE_DEPTH $SCOPE_DEPTH with EXIT_CODE $EXIT_CODE"
#     SCOPE_DEPTH=$((SCOPE_DEPTH - 1))

#     if [[ "${#SCOPE_STACK[@]}" -gt 0 ]]; then
#         SCOPE_CMD="${SCOPE_STACK[${#SCOPE_STACK[@]} - 1]}"
#         log "end_cmd resetting SCOPE_CMD to $SCOPE_CMD"
#         unset SCOPE_STACK["${#SCOPE_STACK[@]} - 1"]
#     else
#         warn "end_cmd called while SCOPE_STACK is empty"
#     fi

#     if [[ ${#SCOPE_STACK[@]} -eq 0 ]]; then
#         log "root cmd is ending..."
#         log "EXIT_CODE: $EXIT_CODE"

#         if [[ -n "$EXIT_MSG" ]]; then
#             log "EXIT_MSG: $EXIT_MSG"
#         fi
        
#         sleep .1
#         exit "$EXIT_CODE"
#     else
#         return "$EXIT_CODE"
#     fi
# }

# get_port_file() {
#     # TODO: check if extension was provided and only add it if not
#     # echo instead of log so we don't get indentation
#     echo "$GTRPAL_DIR"/src/ports/"$T3_PORT"/tools/"$T3_PORT"_"$1".sh
# }

# import_port_script() {
#     PORT_FILE=$(get_port_file "$1")

#     # log "running $T3_PORT $1 file $PORT_FILE"
    
#     if [ -e "$PORT_FILE" ]; then
#         # log "executing $T3_PORT $1 file $PORT_FILE"
#         import "$PORT_FILE"
#     else
#         log "ERROR: $T3_PORT $1 file $PORT_FILE not found"
#     fi
# }

# get_args() {
#     if [[ (-z "$1") || (-z "$2")]]; then
#         error "get_args requires at least two arguments"
#     else
#         START=$(($1 + 2))
#         END=$(($2 + 2))
        
#         echo "START=$START, END=$END"
        
#         ARGS=("${@:$START:$((END - START))}")
        
#         export ARGS
#         echo GET_ARGS RESULT: "${ARGS[@]}"
#     fi
# }

# venv_deactivate () {
#     if [[ -z "$VIRTUAL_ENV" ]]; then
#         error "no venv is active"
#     fi

#     log "deactivating py venv $VIRTUAL_ENV"

#     # Initialize the variables required by deactivate function
#     _OLD_VIRTUAL_PS1="${PS1:-}"
#     _OLD_VIRTUAL_PATH="$PATH"
#     if [ -n "${PYTHONHOME:-}" ] ; then
#         _OLD_VIRTUAL_PYTHONHOME="${PYTHONHOME:-}"
#     fi

#     # reset old environment variables
#     if [ -n "${_OLD_VIRTUAL_PATH:-}" ] ; then
#         PATH="${_OLD_VIRTUAL_PATH:-}"
#         export PATH
#         unset _OLD_VIRTUAL_PATH
#     fi
#     if [ -n "${_OLD_VIRTUAL_PYTHONHOME:-}" ] ; then
#         PYTHONHOME="${_OLD_VIRTUAL_PYTHONHOME:-}"
#         export PYTHONHOME
#         unset _OLD_VIRTUAL_PYTHONHOME
#     fi

#     # Call hash to forget past commands. Without forgetting
#     # past commands the $PATH changes we made may not be respected
#     hash -r 2> /dev/null

#     if [ -n "${_OLD_VIRTUAL_PS1:-}" ] ; then
#         PS1="${_OLD_VIRTUAL_PS1:-}"
#         export PS1
#         unset _OLD_VIRTUAL_PS1
#     fi

#     unset VIRTUAL_ENV
#     unset VIRTUAL_ENV_PROMPT

#     log "venv deactivated $VIRTUAL_ENV"
#     log "PATH=$PATH"
# }

# venv_activate () {
#     USE_PARENT=0
#     DEACTIVATE=0
#     CREATE=0

#     verbose "venv_activate: $*"

#     TEMP=$(getopt -o 'udn' -al '--use-parent,--deactivate,--create' -n 'venv_activate' -- "$@")

#     if [ $? -ne 0 ]; then
#         echo 'venv_activate: invalid arguments, terminating...' >&2
#         RESULT=1
#     else
#         # Note the quotes around "$TEMP": they are essential!
#         eval set -- "$TEMP"
#         unset TEMP

#         while [ $# -ge 1 ]; do
#             case "$1" in
#                 -u)
#                     USE_PARENT=1
#                     shift
#                     break
#                 ;;
#                 -d)
#                     DEACTIVATE=1
#                     shift
#                     break
#                 ;;
#                 -n)
#                     CREATE=1
#                     shift
#                     break
#                 ;;
#                 '--')
#                     shift
#                     break
#                 ;;
#                 :)
#                     error "Option -${1} requires an argument."
#                     RESULT=1
#                     shift
#                     break
#                 ;;
#                 *)
#                     error "Invalid option: -${1}."
#                     RESULT=1
#                     break
#                 ;;
#             esac
#         done
#     fi

#     info "ARG1=$1"

#     if [[ -z "$1" ]]; then
#         CWD=$(cwd)
#         env="$CWD/.venv"
#     else
#         CWD=$(realpath "$1")
#         if [[ $(basename "$CWD") == ".venv" ]]; then
#             env="$CWD"
#         else
#             env="$CWD/.venv"
#         fi
#     fi

#     verbose "venv_activate: CWD=$env"
#     verbose "venv_activate: env=$env"

#     if [[ -n "$VIRTUAL_ENV" ]]; then
#         if [[ "$VIRTUAL_ENV" == "$env" ]]; then
#             info "venv $VIRTUAL_ENV is already active"
#             return 0
#         else
#             warn "venv '$VIRTUAL_ENV' is already active, it must be deactivated before activating another"
#             if [[ "$DEACTIVATE" -eq 0 ]]; then
#                 info "do you want to: \n  (d)eactivate the current venv?\n  (u)se the current venv?\n  (c)ancel the operation?"
#                 read -r
#             else
#                 REPLY="d"
#             fi

#             if [[ "$REPLY" == "c" ]]; then
#                 warn "cancelling operation"
#                 return 1
#             elif [[ "$REPLY" == "d" ]]; then
#                 info "deactivating current venv $VIRTUAL_ENV"
#                 venv_deactivate
#                 if [[ -n "$VIRTUAL_ENV" ]]; then
#                     error "venv '$VIRTUAL_ENV' is still active after deactivation"
#                     return 1
#                 else
#                     info "successfully deactivated venv $VIRTUAL_ENV"
#                 fi
#             elif [[ "$REPLY" == "u" ]]; then
#                 info "using current venv $VIRTUAL_ENV"
#                 return 0
#             else
#                 warn "invalid option: '$REPLY', cancelling operation..."
#                 return 1
#             fi
#         fi
#     fi

#     if [[ -z "$env" || ! -d "$env" ]]; then
#         search_dir="$CWD"
#         # search up the parent dir for a .venv
#         warn "no venv exists at $env, searching parent directories for parent env..."
#         while [[ ! -d "$env" && -d "$search_dir" && "$search_dir" != "/" ]]; do
#             search_dir=$(realpath "$search_dir/..")
#             env="$search_dir/.venv"
#             verbose "checking for venv at $env"
#         done

#         if [[ -d "$env" ]]; then
#             info "found parent venv at $env"
#             if [[ "$USE_PARENT" -eq 0 ]]; then
#                 warn "do you want to use the parent venv: '$env'? (y/n)"
#                 read -r
#             else
#                 REPLY="y"
#             fi

#             if [[ "$REPLY" != "y" ]]; then
#                 warn "venv not activated, exiting..."
#                 return 1
#             fi
#         else
#             # no venv found, create one
#             env="$CWD/.venv"

#             if [[ "$CREATE" -eq 0 ]]; then
#                 warn "no venv found, do you want to create a new venv at $env? (y/n)"
#                 read -r
#             else
#                 REPLY="y"
#             fi

#             if [[ "$REPLY" != "y" ]]; then
#                 warn "venv not created, exiting..."
#                 return 1
#             fi
#             # create a new venv
#             info "creating new venv at $env"

#             python3 -m venv --system-site-packages "$env"

#             if [[ -d "$env" ]]; then
#                 info "venv successfully created at $env"
#             else
#                 error "unable to create venv at $env"
#                 return 1
#             fi
#         fi
#     fi

#     if [[ -f "$env/bin/activate" ]]; then
#         PY_ENV="$env"
#         PY_BIN="$PY_ENV/bin"

#         log "activating py venv $PY_ENV"
#         source "$PY_BIN/activate"

#         export PY_ENV
#         export PY_BIN

#         return 0
#     else
#         error "venv_activate could not find activate script at $env/bin/activate"
#         return 1
#     fi
# }

# capture() {
#     result="$("$@")"
#     log '%s\n'$result
# }

# check_for_errors() {
#     log "checking for errors agains result: $result"
#     # result="$1"
#     matches=("$@")
#     unset "matches[0]"
#     for match in "${matches[@]}"; do
#         log "checking for error: $match"
#         if [[ "$1" =~ "$match" ]]; then
#             error "command error detected: ${BASH_REMATCH[0]}"
#             envar EXIT_CODE 1
#             break
#         fi
#     done
# }

# install_aptdeps() {
#     if [[ -z "$1" ]]; then
#         error "install_aptdeps requires a depsfile argument"
#     else    
#         depsfile="$1"
        
#         if [ -f "$depsfile" ]; then
#             verbose "loading apt dependencies"
#             apt_deps="$(cat "$depsfile")"

#             # uncomment to install one-by-one
#             # for  dep in $apt_deps; do
#             #     echo "installing apt dependency $dep"
#             # done

#             # uncomment to install all at once
#             info "installing apt dependencies: $apt_deps"
#             sudo apt-get install -y $apt_deps
#         else
#             warn "no aptdeps file found at $depsfile"
#         fi
#     fi
# }

# begin_section() {
#     printf "\n\n================================================================================\n"
#     echo "${1^^}"
#     echo "================================================================================"
# }

# end_section() {
#     printf "================================================================================\n\n"
# }



# is_true() {
#     shopt -s nocasematch
    
#     if [[ -z "$1" || "$1" =~ ^(true|yes|y|on|1)$ ]]; then
#         return 0
#     else
#         return
#     fi
# }

# is_false() {
#     shopt -s nocasematch
#     if [[ $1 =~ ^(false|no|n|off|0|)$ ]]; then
#         return 0
#     else
#         return
#     fi
# }

# is_success() {
#     if [[ $1 =~ ^(true|yes|y|on|0)$ ]]; then
#         return 0
#     else
#         return
#     fi
# }

# is_failure() {
#     shopt -s nocasematch
#     if [[ -z "$1" || "$1" =~ ^(false|no|n|off|[1-9]|)$ ]]; then
#         return 0
#     else
#         return
#     fi
# }

# stamp_build_time() {
#     if [[ -z "$1" ]]; then
#         build_dir=$(cwd)
#     else
#         build_dir="$1"
#     fi

#     if [[ -d "$build_dir" ]]; then
#         verbose "stamping build time to $build_dir"
#         if [[ -z "$BUILD_TIME" ]]; then
#             BUILD_TIME=$(date +%s)
#             export BUILD_TIME
#         fi
#         build_file="$build_dir/build_time"
#         echo "$BUILD_TIME" > "$build_file"
#         verbose "stamped build time $BUILD_TIME to $build_file"
#     else
#         error "no build directory found at $build_dir"
#         return 1
#     fi
# }

# # TODO: move build specific login in check_for_newer to check_for_newer_build
# # make check_for_newer generic file or dir comparison, and check_for_newer_build
# # will look for build_time files, etc. and pass proper args to check_for_newer
# : <<'COMMENT'
# checks for newer files and/or compares two directories depending on the input args

#   args:
#     $1[*src_dir]  - the root dir of the files to be checked against either a) arg $2[dst_dir] if present,
#                    or the 'build_time' file located in the src_dir, if present.
#                    if omitted, the current working directory will be checked for a build_time file.

#     $2[*dst_dir] - the destination dir to compare src_dir too. files will be compared based on
#                    relative path/name to the corresponding root dir (src_dir/dst_dir).
#                    if 'dst_dir' points to a build_time file, then that file will be used
#                    to compare timestamps with src_dir files.
#                    if omitted, src_dir files will be comared to the timestamp of the build_time
#                    file found at 'src_root/build_time' if it exists. else, it will fail.
    
#     options:
#       -s: sets src_dir. (default: .)
#       -d: sets dst_dir. (default: NONE)
#       -p: sets the file pattern to glob. (default: *.*)
# COMMENT
# check_for_newer() {
#     NEWER_FILES=()
#     NEWER_FILES_COUNT=0
#     pattern="*.*"
#     src_dir="$1"
#     dst_dir="$2"
#     RESULT=0
#     FRESH_BUILD=0

#     # Usage:
#     #     getopt <optstring> <parameters>
#     #     getopt [options] [--] <optstring> <parameters>
#     #     getopt [options] -o|--options <optstring> [options] [--] <parameters>

#     #     Parse command options.

#     #     Options:
#     #     -a, --alternative             allow long options starting with single -
#     #     -l, --longoptions <longopts>  the long options to be recognized
#     #     -n, --name <progname>         the name under which errors are reported
#     #     -o, --options <optstring>     the short options to be recognized
#     #     -q, --quiet                   disable error reporting by getopt(3)
#     #     -Q, --quiet-output            no normal output
#     #     -s, --shell <shell>           set quoting conventions to those of <shell>
#     #     -T, --test                    test for getopt(1) version
#     #     -u, --unquoted                do not quote the output

#     #     -h, --help                    display this help
#     #     -V, --version                 display version

#     echo "check_for_newer $*"

#     TEMP=$(getopt -o ':s:d:p:' -al '--src,--dst,--pattern' -n 'check_for_newer' -- "$@")

#     if [ $? -ne 0 ]; then
#         echo 'check_for_newer: invalid arguments, terminating...' >&2
#         RESULT=1
#     else
#         # Note the quotes around "$TEMP": they are essential!
#         eval set -- "$TEMP"
#         unset TEMP

#         while [ $# -ge 1 ]; do
#             case "$1" in
#                 -s)
#                     src_dir="$2"
#                     shift
#                     shift
#                 ;;
#                 -d)
#                     dst_dir="$2"
#                     shift
#                     shift
#                 ;;
#                 -p)
#                     pattern="$2"
#                     shift
#                     shift
#                 ;;
#                 '--')
#                     shift
#                     break
#                 ;;
#                 :)
#                     error "Option -${1} requires an argument."
#                     RESULT=1
#                     shift
#                     break
#                 ;;
#                 *)
#                     error "Invalid option: -${1}."
#                     RESULT=1
#                     break
#                 ;;
#             esac
#         done
#     fi

#     if is_success "$RESULT"; then
#         if [[ -f "$src_dir" ]]; then
#             file_name=$(basename "$src_dir")
#             if [[ "$file_name" == "build_time" ]]; then
#                 src_build_file="$2"
#                 src_build_time=$(cat "$src_build_file")
#                 verbose "comparing with build_time file: $2"
#             else
#                 error "src_file points to a file that is not build_time"
#                 RESULT=1
#             fi
#         elif [[ ! -d "$src_dir" ]]; then
#             RESULT=1
#             error "no src_dir directory or build_tile found at $1"
#         fi
#     else
#         warn "check_for_newer failure 1, RESULT=$RESULT"
#     fi
    
#     if is_success "$RESULT"; then
#         if [[ -f "$dst_dir" ]]; then
#             verbose "build_time exists: $dst_dir"
#             file_name=$(basename "$dst_dir")
#             if [[ "$file_name" == "build_time" ]]; then
#                 src_build_file="$dst_dir"
#                 src_build_time=$(cat "$src_build_file")
#                 verbose "comparing with build_time file: $src_build_file"
#             fi
#         elif [[ -d "$dst_dir" ]]; then
#             verbose "dst_dir exists: $dst_dir"
#             if [[ -f "$dst_dir/build_time" ]]; then
#                 src_build_file="$dst_dir/build_time"
#                 src_build_time=$(cat "$src_build_file")
#                 verbose "comparing with build_time file: $src_build_file: $src_build_time"
#             else
#                 verbose "no build_time found at $dst_dir/build_time, comparing with individual files in dst_dir: $dst_dir"
#             fi
#         elif [[ -f "$src_dir/build_time"  ]]; then
#             src_build_file="$src_dir/build_time"
#             src_build_time=$(cat "$src_build_file")
#             verbose "comparing with build_time file: $src_build_file"
#         else
#             warn "no dst_dir directory specified or build_time found at $1. defaulting to assumption this is a first build."
#             FRESH_BUILD=1
#         fi
#     else
#         warn "check_for_newer failure 2, RESULT=$RESULT"
#     fi
    
#     if is_failure $RESULT; then
#         error "check_for_newer failure 3, RESULT=$RESULT"
#     elif is_true $FRESH_BUILD; then
#         verbose "fresh build detected, no comparison needed"
#         RESULT=0
#     else
#         # if [[ -z "$3" ]]; then
#         #     verbose "no pattern specified, searching *.*"
#         #     pattern="*.*"
#         # else
#         #     pattern="$3"
#         #     verbose "search pattern: $pattern specified"
#         # fi

#         if [[ -n "${CHECK_PATTERN[*]}" ]]; then
#             for p in "${CHECK_PATTERN[@]}"; do
#                 verbose "checking for pattern: $pattern"
#                 if [[ -z "$pattern" ]]; then
#                     pattern="-iname $p"
#                 else
#                     pattern="$pattern -o -iname $p"
#                 fi
#             done
#         fi

#         if [[ -n "$src_build_time" ]]; then
#             info "src_build_time is $src_build_time. checking for any files in $src_dir newer than $src_build_file"
#             # find "$dst_dir" -type f -newer "$src_build_file" -name "*.py"
#             dst_found=$(find "$src_dir" -type f -newer "$src_build_file" -name "$pattern")
#             read -ra dst_files <<< "$dst_found"
#             # verbose "found ${dst_files[@]} newer files in $dst_dir"

#             for dst_file in "${dst_files[@]}"; do
#                 # verbose "found $dst_file"
#                 NEWER_FILES+=("$dst_file")
#             done
#         else
#             verbose "no src_build_time found at $src_dir/build_time, comparing individual file timestamps..."
#             src_files=$(find "$src_dir" -type f -name "$pattern")

#             # verbose "found ${src_files} files in $src_dir"

#             for src_file in "${src_files[@]}"; do
#                 src_name=$(basename "$src_file")
#                 rel_file=${src_file#"$src_dir/"}
#                 dst_file="$dst_dir/$rel_file"
#                 # verbose "searching for newer file: $dst_file"

#                 dst_newer=$(find "$dst_file" -type f -newer "$src_file" -name "$src_name")
#                 if [[ ! -z "$dst_newer" ]]; then
#                     NEWER_FILES+=("$dst_newer")
#                 fi
#             done
#         fi

#         if [[ "${#NEWER_FILES[@]}" -le 0 ]]; then
#             verbose "no newer files found in $src_dir"
#             NEWER_FILES_COUNT=0
#         else
#             NEWER_FILES_COUNT=${#NEWER_FILES[@]}
#             warn "$NEWER_FILES_COUNT newer files found in $src_dir:"
#             for newer_file in "${NEWER_FILES[@]}"; do
#                 # log "      - $dst_file"
#                 # log -e "\e[0;35;m$dst_file\e[0m"
#                 log -e "\e[0;35m    > $newer_file\e[0m"
#             done
#         fi
#     fi

#     export RESULT
#     export NEWER_FILES
#     export NEWER_FILES_COUNT
#     export FRESH_BUILD
#     return "$NEWER_FILES_COUNT"
# }

# check_for_newer_build() {
#     # begin_section "check_for_newer_build: $*"
    
#     check_for_newer "$@"

#     verbose "check_for_newer finished, RESULT=$RESULT"

#     var FORCE_BUILD
#     var CANCEL_BUILD

#     if is_failure "$RESULT"; then
#         error "check_for_newer failed with RESULT=$RESULT, canceling build"
#         CANCEL_BUILD=1
#     elif [[ $NEWER_FILES_COUNT -gt 0 ]]; then
#         error "detected modified build files, canceling build"
#         CANCEL_BUILD=1
#     else
#         info "build proceeding"
#         CANCEL_BUILD=0
#     fi

#     export CANCEL_BUILD



#     verify_build_result "$CANCEL_BUILD"

#     # end_section "check_for_newer_build"

#     return $CANCEL_BUILD
# }

# verify_build_result() {
#     if [[ -z "$1" ]]; then
#         cancel_result="$CANCEL_BUILD"
#         verbose "using CANCEL_BUILD var $CANCEL_BUILD"
#     else
#         cancel_result="$1"
#         verbose "using input arg $1"
#     fi

#     if [[ -z "$cancel_result" ]]; then
#         warn "cancel_result is empty: $cancel_result, canceling build"
#         cancel_result=1
#         var cancel_result
#     fi

#     if is_false "$cancel_result"; then
#         verbose "build result is OK: $cancel_result"
#     else
#         if is_true $FORCE_BUILD; then
#             warn "build was canceled but FORCE_BUILD is set, continuing with build"
#         else
#             fatal "build result is FAIL: $cancel_result" "$cancel_result"
#         fi
#     fi
# }

# load_env_file() {
#     if [[ -z "$1" ]]; then
#         error "load_env_file requires a file argument"
#         return 1
#     fi

#     env_file="$1"

#     if [[ -f "$env_file" ]]; then
#         info "loading .env file: $env_file"

#         while IFS='=' read -r key value; do
#             if [[ -n "$key" ]]; then
#                 if [[ "$key" == \#* ]]; then
#                     #skip any comment lines
#                     continue
#                 fi
#                 export "$key"="$value"
#                 verbose "loaded env var: $key=$value"
#             fi
#         done < "$env_file"
#     else
#         error "file not found: $env_file"
#         return 1
#     fi

#     verbose "finished loading .env file: $env_file"
# }

# load_env() {
#     FILE_NAME=
#     ENV_FILES=()
#     TEMP=$(getopt -o ':fn:' -al '--force,--name' -n 'sync_env' -- "$@")

#     if [ $? -ne 0 ]; then
#         echo 'check_for_newer: invalid arguments, terminating...' >&2
#         RESULT=1
#     else
#         # Note the quotes around "$TEMP": they are essential!
#         eval set -- "$TEMP"
#         unset TEMP

#         while [ $# -ge 1 ]; do
#             case "$1" in
#                 -f|--force)
#                     info "FORCE_SYNC=1"
#                     FORCE_SYNC=1
#                     shift
#                 ;;
#                 -n|--name)
#                     shift
#                     FILE_NAME="$1"
#                     shift
#                 ;;
#                 '--')
#                     shift
#                     break
#                 ;;
#                 :)
#                     error "Option -${1} requires an argument."
#                     RESULT=1
#                     shift
#                     break
#                 ;;
#                 *)
#                     error "Invalid option: -${1}."
#                     RESULT=1
#                     break
#                 ;;
#             esac
#         done
#     fi

#     if [[ $RESULT -ne 0 ]]; then
#         echo "usage: sync_env.sh [-f|--force -n|--name <op_item_name>]"
#         exit "$RESULT"
#     fi

#     if [[ -z "$1" ]]; then
#         ENV_FILE=$(cwd)
#     else
#         ENV_FILE=$1
#     fi

#     if [[ -n "$FILE_NAME" ]]; then
#         ENV_FILE="$ENV_FILE/$FILE_NAME"
#         if [[ -f "$ENV_FILE" ]]; then
#             ENV_FILES+=("$ENV_FILE")
#         else
#             error "ERROR: file not found: $ENV_FILE"
#             exit 1
#         fi
#     elif [[ ! -f "$ENV_FILE" ]]; then
#         files=($(find "$ENV_FILE" -name "*.env"))
#         file_count=${#files[@]}

#         if [[ $file_count -eq 0 ]]; then
#             error "ERROR: no .env files found"
#             exit 1
#         elif [[ $file_count -gt 1 ]]; then
#             while [[ ! -f "$ENV_FILE" ]]; do
#                 log "found multiple .env files:"
#                 for file in "${files[@]}"; do
#                     ENV_FILES+=("$file")
#                 done
#             done
#         else
#             ENV_FILES+=("${files[0]}")
#         fi
#     fi

#     for env_file in "${ENV_FILES[@]}"; do
#         load_env_file "$env_file"
#     done

#     info "finished loading .env files"
# }


# install_aptdeps() {
#     if [[ -z "$1" ]]; then
#         deps_file="$(cwd)/aptdeps"
#     else
#         deps_file=$(realpath "$1")
#     fi

#     if [[ ! -f "$deps_file" ]]; then
#         error "no aptdeps file found at $deps_file"
#         return 1
#     fi
    
#     info "processing aptdeps file: $deps_file"
#     echo "loading apt dependencies"
#     apt_deps_list="$(cat "$deps_file")"

#     if [[ -z "$apt_deps_list" ]]; then
#         error "no apt dependencies found in $deps_file"
#         return 1
#     fi
    
#     apt_deps=""

#     for dep in $apt_deps_list; do
#         if [[ "$dep" =~ ^# ]]; then
#             # skip comments
#             continue
#         fi
#         echo "found apt dependency: $dep"
#         apt_deps="$apt_deps $dep"
#     done

#     info "installing apt deps: $apt_deps"
#     sudo apt-get install -y "$apt_deps"

#     return 0
# }

# install_pipdeps() {
#     if [[ -z "$VIRTUAL_ENV" ]]; then
#         error "no venv is active, cannot install pip dependencies"
#         return 1
#     else
#         info "install_pipdeps: venv is active: $VIRTUAL_ENV"
#     fi

#     if [[ -z "$1" ]]; then
#         CWD=$(cwd)
#         deps_file="$CWD/pipdeps"
#         reqs_file="$CWD/requirements.txt"
#     else
#         if [[ $(basename "$1") == "pipdeps" ]]; then
#             deps_file="$1"
#             reqs_file="$(dirname "$1")/requirements.txt"
#         else
#             deps_file="$1/pipdeps"
#             reqs_file="$1/requirements.txt"
#         fi
#     fi

#     if [[ ! -f "$deps_file" ]]; then
#         error "no pipdeps file found at $deps_file"
#         return 1
#     fi
    
#     info "processing pipdeps file: $deps_file"
#     pipdeps_list="$(cat "$deps_file")"

#     if [[ -z "$pipdeps_list" ]]; then
#         error "no pip dependencies found in $deps_file"
#         return 1
#     fi
    
#     # pipdeps=""

#     if [[ -f "$reqs_file" ]]; then
#         info "requirements.txt file found at $reqs_file.\ndo you want to overwrite it? (y/n)"
#         read -r

#         if [[ "$REPLY" == "y" ]]; then
#             info "overwriting requirements.txt file at $reqs_file"
#             rm "$reqs_file"
#             touch "$reqs_file"
#         else
#             info "keeping existing requirements.txt file at $reqs_file"
#             return 0
#         fi
#     else
#         info "no requirements.txt file found at $reqs_file"
#     fi

#     for dep in $pipdeps_list; do
#         if [[ "$dep" =~ ^# ]]; then
#             # skip comments
#             continue
#         fi
#         echo "found pip dependency: $dep"
#         echo "$dep" >> "$reqs_file"
#     done

#     # info "generating $reqs_file"
#     # echo "$pipdeps" > "$reqs_file"

#     # TODO: maybe an option to install directly instead of from requirements.txt?
#     # info "installing pip deps: $apt_deps"
#     # pip3 install "$pipdeps"

#     return 0
# }

# install_py() {
#     if [[ -z "$1" ]]; then
#         envar py_path "$(cwd "$@")"
#     else
#         envar py_path "$(realpath "$1")"
#     fi

#     if [[ ! -d "$py_path" ]]; then
#         error "no python project found at path: $py_path"
#         return
#     else
#         verbose "python project found at path: $py_path"
#     fi

#     info "ensuring python venv is active"
    
#     if ! venv_activate "$py_path"; then
#         error "failed to activate venv at $py_path"
#         return
#     fi

#     if [[ -f "$py_path/aptdeps" ]]; then
#         info "installing apt dependencies from $py_path/aptdeps"
#         install_aptdeps "$py_path/aptdeps"
#     else
#         verbose "no aptdeps file found at $py_path/aptdeps"
#     fi

#     if [[ -f "$py_path/pipdeps" ]]; then
#         verbose "adding pip dependencies to requirements.txt"
#         install_pipdeps "$py_path/pipdeps"
#     fi

#     reqs_file="$py_path/requirements.txt"

#     if [[ -f "$reqs_file" ]]; then
#         info "installing py package: '$py_path' with requirements: '$reqs_file'"
#         verbose "pip3 install -r $py_path/requirements.txt $py_path"

#         if ! pip3 install -r "$py_path/requirements.txt" "$py_path"; then
#             error "failed to install python package from $py_path"
#             return 1
#         fi
#     else
#         warn "no requirements.txt file found at $reqs_file, installing without requirements.txt"
#         if ! pip3 install -e "$py_path"; then
#             error "failed to install python package from $py_path"
#             return 1
#         fi
#     fi

#     stamp_build_time "$py_path"
# }