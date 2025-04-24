while getopts "p:c:" opt; do
    case $opt in
        p) path=$OPTARG ;;
        c) command=$OPTARG ;;
        *) echo "Usage: $0 -p <path> -c <command>"; exit 1 ;;
    esac
done

if [[ -z "$path" || -z "$command" ]]; then
    echo "Usage: $0 -p <path> -c <command>"
    exit 1
fi

list_all() {
    if [[ ! -f "$path" ]]; then
        echo "Logfile not found: $path"
        exit 1
    fi

    grep "EXEC_REPORT" "$path" | while read -r line; do
        src=$(echo "$line" | awk '{print $3}')
        tgt=$(echo "$line" | awk '{print $5}')
        last_sync=$(echo "$line" | cut -d']' -f1 | tr -d '[')
        result=$(echo "$line" | awk -F'result:' '{print $2}' | awk '{print $1}' | tr -d ')')

        echo "$src -> $tgt [Last Sync: $last_sync] [$result]"
    done
}

list_monitored() {
    if [[ ! -f "$path" ]]; then
        echo "Logfile not found: $path"
        exit 1
    fi

    grep "Monitoring started for" "$path" | while read -r line; do
        src=$(echo "$line" | awk -F'Monitoring started for ' '{print $2}')
        last_sync=$(echo "$line" | cut -d']' -f1 | tr -d '[')
        tgt=$(grep "Added directory: $src" "$path" | awk '{print $6}')
        echo "$src -> $tgt [Last Sync: $last_sync]"
    done
}

list_stopped() {
    if [[ ! -f "$path" ]]; then
        echo "Logfile not found: $path"
        exit 1
    fi

    grep "Monitoring stopped for" "$path" | while read -r line; do
        src=$(echo "$line" | awk -F'Monitoring stopped for ' '{print $2}')
        last_sync=$(echo "$line" | cut -d']' -f1 | tr -d '[')
        tgt=$(grep "Added directory: $src" "$path" | awk '{print $6}')
        echo "$src -> $tgt [Last Sync: $last_sync]"
    done
}

purge() {
    if [[ -f "$path" || -d "$path" ]]; then
        echo "Deleting $path..."
        rm -rf "$path"
        echo "Purge complete."
    else
        echo "Nothing to delete: $path"
    fi
}

# Choose and execute command
case "$command" in
    listAll) list_all ;;
    listMonitored) list_monitored ;;
    listStopped) list_stopped ;;
    purge) purge ;;
    *)
        echo "Unknown command: $command"
        echo "Available commands: listAll, listMonitored, listStopped, purge"
        exit 1
        ;;
esac
