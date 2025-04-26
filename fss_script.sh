if [ "$#" -ne 4 ]; then
    echo "Usage: $0 -p <path> -c <command>"
    exit 1
fi

while getopts ":p:c:" opt; do
    case $opt in
        p) path="$OPTARG" ;;
        c) command="$OPTARG" ;;
        \?) echo "Invalid option: -$OPTARG" >&2; exit 1 ;;
        :) echo "Option -$OPTARG requires an argument." >&2; exit 1 ;;
    esac
done

if [ ! -e "$path" ]; then
    echo "Error: Path '$path' does not exist."
    exit 1
fi



case "$command" in
    listAll)
        grep "EXEC_REPORT" "$path" | while read -r line; do
            src=$(echo "$line" | awk '{print $4}')
            tgt=$(echo "$line" | awk '{print $6}')
            time=$(echo "$line" | awk '{print $1" "$2}' | tr -d '[]')
            result=$(echo "$line" | grep -o "result:[A-Z]*" | cut -d':' -f2)

            case $result in
                SUCCESS) status="SUCCESS" ;;
                ERROR) status="ERROR" ;;
                PARTIAL) status="PARTIAL" ;;
                *) status="UNKNOWN" ;;
            esac

            echo "$src -> $tgt [Last Sync: $time] [$status]"
        done
        ;;

    listMonitored)
        grep "Monitoring started for" "$path" | while read -r line; do
            src=$(echo "$line" | awk '{print $6}')
            time=$(echo "$line" | awk '{print $1" "$2}' | tr -d '[]')
            echo "$src [Last Sync: $time]"
        done
        ;;

    listStopped)
        grep "Monitoring stopped for" "$path" | while read -r line; do
            src=$(echo "$line" | awk '{print $6}')
            time=$(echo "$line" | awk '{print $1" "$2}' | tr -d '[]')
            echo "$src [Last Sync: $time]"
        done
        ;;

    purge)
        if [ -d "$path" ]; then
            echo "Deleting $path..."
            rm -rf "$path"
            echo "Purge complete."
        elif [ -f "$path" ]; then
            echo "Deleting $path..."
            rm -f "$path"
            echo "Purge complete."
        else
            echo "Cannot purge: $path is neither a file nor a directory."
        fi
        ;;

    *)
        echo "Unknown command: $command"
        exit 1
        ;;
esac
