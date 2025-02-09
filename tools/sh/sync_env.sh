#!/usr/bin/bash


source "$GTRPAL_DIR/tools/sh/util.sh"


FORCE_SYNC=0
FILE_NAME=
OP_FORMAT="json"
export OP_FORMAT

TEMP=$(getopt -o ':fn:' -al '--force,--name' -n 'sync_env' -- "$@")

if [ $? -ne 0 ]; then
    echo 'check_for_newer: invalid arguments, terminating...' >&2
    RESULT=1
else
    # Note the quotes around "$TEMP": they are essential!
    eval set -- "$TEMP"
    unset TEMP

    while [ $# -ge 1 ]; do
        case "$1" in
            -f|--force)
                info "FORCE_SYNC=1"
                FORCE_SYNC=1
                shift
            ;;
            -n|--name)
                shift
                FILE_NAME="$1"
                shift
            ;;
            '--')
                shift
                break
            ;;
            :)
                error "Option -${1} requires an argument."
                RESULT=1
                shift
                break
            ;;
            *)
                error "Invalid option: -${1}."
                RESULT=1
                break
            ;;
        esac
    done
fi


if [[ $RESULT -ne 0 ]]; then
    echo "usage: sync_env.sh [-f|--force -n|--name <op_item_name>]"
    exit "$RESULT"
fi

if [[ -z "$1" ]]; then
    ENV_FILE=$(cwd)
    # info "no file specified, searching for .env files in current directory"
else
    ENV_FILE=$1
fi

if [[ -n "$FILE_NAME" ]]; then
    ENV_FILE="$ENV_FILE/$FILE_NAME"
elif [[ ! -f "$ENV_FILE" ]]; then
    files=($(find "$ENV_FILE" -name "*.env"))
    file_count=${#files[@]}

    if [[ $file_count -eq 0 ]]; then
        
        error "ERROR: no .env files found"
        exit 1
    elif [[ $file_count -gt 1 ]]; then
        while [[ ! -f "$ENV_FILE" ]]; do
            log "found multiple .env files:"
            i=1
            for file in "${files[@]}"; do
                log -e "\e[1;36m$i: $file\e[0m"
                i=$((i+1))
            done

            log "select a .env file"
            printf "(1-%s): " "$file_count"
            read -r choice

            if [[ "$choice" == "q" || "$choice" == "quit" ]]; then
                info "sync cancelled."
                exit 0
            fi
            
            if [[ $choice -gt $file_count || $choice -lt 0 ]]; then
                error "ERROR: invalid choice: $choice, must select an option between 1-$file_count"
            else
                ENV_FILE=${files[$choice-1]}
            fi
        done
    else
        ENV_FILE=${files[0]}
    fi
# else
#     info "using file: $ENV_FILE"
fi

# if [[ ! -f "$ENV_FILE" ]]; then
#     error "no .env files found: $ENV_FILE"
#     exit 1
# fi

if [[ -z "$FILE_NAME" ]]; then
    FILE_NAME=$(basename "$ENV_FILE")
fi

op_content=$(op read "op://dev/$FILE_NAME/notesPlain")

if [[ -z "$op_content" ]]; then
    if [[ -f "$ENV_FILE" ]]; then
        local_content=$(cat "$ENV_FILE")

        if [[ -z "$local_content" ]]; then
            error "item $FILE_NAME not in OnePassword and local file is empty: $ENV_FILE"
            exit 1
        else
            warn "$FILE_NAME found locally, but not in OnePassword"
            log -e "\e[0;33mwould you like to create the item in OnePassword from the local file?\e[0m"
            log -e "\e[3;36m(create $FILE_NAME)\e[0m"
            printf "(y/n): "
            read -r choice

            if [[ "$choice" == "y" || "$choice" == "yes" || "$choice" == "1" ]]; then
                op item create --category 003 --vault dev --title "$FILE_NAME" notesPlain="$local_content"

                # op create item create --category "Login" "gtrpal.env" --notes-plain "$ENV_FILE"
                info "item created: $FILE_NAME"
            else
                notice "no changes were made."
            fi

            exit 0
        fi
    else
        error "ERROR: could not find item in OnePassword: $FILE_NAME"
        exit 1
    fi
fi

# TODO: store each .env as a separate entry in OP? or maintain one item with each
# .env file as a separate section/field?
op_last_updated=$(op item get "$FILE_NAME" --format json | jq -r '.updated_at')
op_last_updated=$(date -d "$op_last_updated")

if [[ -f "$ENV_FILE" ]]; then
    local_last_updated=$(date -r "$ENV_FILE")
    local_content=$(cat "$ENV_FILE")

    local_csum=$(cat "$ENV_FILE" | sha256sum)
    op_csum=$(echo "$op_content" | sha256sum)
    # op_csum=$(op read "op://personal/$FILE_NAME/notesPlain" | sha256sum)
else
    warn "$FILE_NAME found in OnePassword but not locally"
    log -e "\e[0;33mwould you like to create the local file from OnePassword contents?\e[0m"
    log -e "\e[3;36m(create $ENV_FILE)\e[0m"
    printf "(y/n): "
    read -r choice

    if [[ "$choice" == "y" || "$choice" == "yes" || "$choice" == "1" ]]; then
        echo "$op_content" > "$ENV_FILE"
        info "file created: $ENV_FILE"
    else
        notice "no changes were made."
    fi
    exit 0
fi

if [[ "$local_csum" == "$op_csum" ]]; then
    notice "the contents of the files are the same"
else
    info "the contents of the files are different:" 
    log -e "\e[2;35mlocal_csum = $local_csum" 
    log -e "   op_csum = $op_csum\e[0m"

    echo
    if [[ "$local_last_updated" > "$op_last_updated" ]]; then
        local_newer=1
        warn "LOCAL FILE IS NEWER but both versions may have changed."
        log -e "\e[3;36mop_last_updated     = $op_last_updated"
        log -e "local_last_updated = $local_last_updated\e[0;32m (NEWER)\e[0m"
    else
        local_newer=0
        warn "OP FILE IS NEWER but both versions may have changed."
        log -e "\e[3;36m op_last_updated     = $op_last_updated \e[0;32m (NEWER)\e[3;36m"
        log -e "local_last_updated = $local_last_updated\e[0m"
    fi

    begin_section "LOCAL CONTENT"
    echo "$local_content"
    end_section

    begin_section "OP CONTENT"
    echo "$op_content"
    end_section
    echo

    if is_true $local_newer; then
        warn "LOCAL FILE IS NEWER, ONEPASSWORD DATA LOSS MAY OCCUR"
        if is_false $FORCE_SYNC; then
            log -e "\e[0;33mDo you really want to overwrite the OnePassword contents with your local changes?\e[0m" choice
            printf "(y/n): "
            read -r choice
        else
            log -e "\e[0;33m-f (FORCE_SYNC) was specified, overwriting data without prompt\e[0m"
        fi
    else
        warn "ONEPASSWORD FILE IS NEWER, LOCAL DATA LOSS MAY OCCUR"
        if is_false $FORCE_SYNC; then
            log -e "\e[0;33mDo you really want to overwrite your local contents with the changes in OnePassword?\e[0m"
            printf "(y/n): "
            read -r choice
        else
            log -e "\e[0;33m-f (FORCE_SYNC) was specified, overwriting data without prompt\e[0m"
        fi
    fi

    if [[ "$choice" == "y" || "$choice" == "yes" || "$choice" == "1" ]]; then
        if is_true $local_newer; then
            info "UPDATING ONEPASSWORD WITH LOCAL CONTENT"
            op item edit gtrpal.env notesPlain="$local_content"
        else
            info "UPDATING LOCAL CONTENT with ONEPASSWORD"
            echo "$op_content" > "$ENV_FILE"
        fi

        info "sync completed."
    else
        notice "no changes were made. the files should be merged manually."
    fi
fi


