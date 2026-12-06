#!/bin/sh
DIR=/shared
LOCK=$DIR/lockfile

mkdir -p "$DIR"
ID=$(cat /proc/sys/kernel/random/uuid)
kolvo=1

exec 9>>"$LOCK"
while true
do
    flock -x 9
    file_count=1
    while true
    do
        file_name=$(printf "%030d" "$file_count")
        file_path="$DIR/$file_name"
        if [ ! -e "$file_path" ]
        then
            echo "container $ID" > "$file_path"
            echo "file number $kolvo" >> "$file_path"
            break
        fi
            file_count=$((file_count + 1))
    done
    flock -u 9
    echo "Создан файл $file_name"
    sleep 1
    rm -f "$file_path"
    echo "Удален файл $file_name"
    kolvo=$((kolvo + 1))
    sleep 1
done