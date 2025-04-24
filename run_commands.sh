#!/bin/bash
DELAY=1

send_cmd() {
  echo "$1"
  sleep $DELAY
}

./bin/fss_console -l console.log <<EOF2
$(send_cmd "add /tmp/src1 /tmp/target1")
$(send_cmd "add /tmp/src2 /tmp/target2")
$(send_cmd "add /tmp/src3 /tmp/target3")

$(send_cmd "status /tmp/src1")
$(send_cmd "status /tmp/src2")
$(send_cmd "status /tmp/not_existing")

$(send_cmd "sync /tmp/src1")
$(send_cmd "sync /tmp/src2")

$(send_cmd "cancel /tmp/src2")
$(send_cmd "cancel /tmp/not_existing")

$(send_cmd "status /tmp/src2")
$(send_cmd "status /tmp/src3")

$(send_cmd "shutdown")
EOF2
