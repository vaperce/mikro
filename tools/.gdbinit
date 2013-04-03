cd ../kernel/
set debug remote 1
target remote | socat /tmp/vboxserial STDIO
