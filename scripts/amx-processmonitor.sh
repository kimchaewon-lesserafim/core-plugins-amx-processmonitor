#!/bin/sh

source /usr/lib/amx/scripts/amx_init_functions.sh
name="amx-processmonitor"

case $1 in
    start|boot)
        ${name} -D
        ;;
    stop|shutdown)
        process_stop_shutdown ${name} 5
        ;;
    restart)
        $0 stop
        $0 start
        ;;
    debuginfo)
        ubus-cli "ProcessMonitor.?"
        ;;
    *)
        echo "Usage : $0 [start|boot|stop|shutdown|debuginfo|restart]"
        ;;
esac
