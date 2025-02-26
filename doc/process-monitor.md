# **Process Fault Monitor**
[Requirements](#processfaultmonitor-requirements) 

[Introduction and High-Level Description](#processfaultmonitor-introductionandhigh-leveldescription)

[Use Case Definition](#processfaultmonitor-usecasedefinition)

[References](#processfaultmonitor-references)

[Architecture](#processfaultmonitor-architecture)

[Implementation](#processfaultmonitor-implementation) 

[Data Model](#processfaultmonitor-datamodel)

[Low-Level API](#processfaultmonitor-low-levelapi)

[API](#processfaultmonitor-api)

[Files](#processfaultmonitor-files) 

[Configurations](#processfaultmonitor-configurations)

[core dump directory structure](#processfaultmonitor-coredumpdirectorystructure)

[Firewall](#processfaultmonitor-firewall)

[Dependants and Dependencies](#processfaultmonitor-dependantsanddependencies) 

[Dependants](#processfaultmonitor-dependants)

[Dependencies](#processfaultmonitor-dependencies)

[Configuration](#processfaultmonitor-configuration)

[Backup/Restore, Upgrade, Reset](#processfaultmonitor-backup/restore,upgrade,reset)

[Web UI](#processfaultmonitor-webui)

[Considerations](#processfaultmonitor-considerations) 

[IPv6](#processfaultmonitor-ipv6)

[Packet Acceleration](#processfaultmonitor-packetacceleration)

[Memory Usage](#processfaultmonitor-memoryusage)

[Boot Time](#processfaultmonitor-boottime)

[Security](#processfaultmonitor-security)

[Remote Management](#processfaultmonitor-remotemanagement)

[Operational Monitoring](#processfaultmonitor-operationalmonitoring)

[Quality](#processfaultmonitor-quality) 

[Project Reference Configuration](#processfaultmonitor-projectreferenceconfiguration)

[Build-time Checks](#processfaultmonitor-build-timechecks)

[Run-time Checks](#processfaultmonitor-run-timechecks)

[Unit Tests](#processfaultmonitor-unittests)

[Logging and Debugging](#processfaultmonitor-logginganddebugging)

[Functional Tests](#processfaultmonitor-functionaltests)

[CI Tests](#processfaultmonitor-citests)

[Certification](#processfaultmonitor-certification)

[Design Review Documentation](#processfaultmonitor-designreviewdocumentation)
# <a name="processfaultmonitor-requirements"></a>**Requirements**
## <a name="processfaultmonitor-introductionandhigh-leveldescription"></a>**Introduction and High-Level Description**
Record process crash information in the data model, with the extension of being able to collect additional information such as a core dump.

- TR-181 data model has been finalised.
  - does not offer any different option as to what type of data to collect. For prplOS:
    - core dump (note; this has privacy implications, as coredumps may contain customer private information)
    - information collected from the /proc/<pid>/ directory, e.g. open file descriptors, memory status etc.
    - the information gathered should be from the host environment, not the pid namespace which is only relevant in the context of the namespace
    - “Reason” parameter is sourced from the signal number.
    - Google breakpad backtraces (requires capture of all symbol files from a prplOS build) → out of scope for this phase; to be placed on the roadmap backlog
      - <https://chromium.googlesource.com/breakpad/breakpad/+/refs/heads/main>
      - <https://chromium.googlesource.com/breakpad/breakpad/+/master/docs/linux_starter_guide.md>
  - does not standardise file format to be uploaded → to be specified for prpOS
    - compressed tar file, containing various files as per above?
  - provides its own command to trigger a file upload to a URL
    - does not match the prpl request to find a common solution per HAPM-76
    - does not offer any granularity as to which data is uploaded
    - could be designed so cwmp can be supported as well, without having to add it to the DM of every software component → [Wouter Cloetens](https://prplfoundationcloud.atlassian.net/wiki/people/636531781cc605b1fd18d04d?ref=confluence) to ask Operators whether cwmp must be supported 17 Apr 2024 → mixed response; may be acceptable
- Granularity as to which information is collected is required. This can be done
  - at build time
    - con: inflexible, as it does not allow an Operator to operationally change a CPE’s configuration
  - in the configuration through the DM (defaults + operational provisioning)
    - con: this implies that, if minimal information is collected by default, any additional data is not available for collection after a problem is identified
  - in the upload command, specifying which information should be uploaded
    - con: this implies that all data most always be collected, which adds unnecessary overhead
## <a name="processfaultmonitor-usecasedefinition"></a>**Use Case Definition**
<https://prplfoundationcloud.atlassian.net/issues/?jql=%20key%20in%20(PCF-1059%2C%20HAPM-71)%20ORDER%20BY%20created%20DESC> 
## <a name="processfaultmonitor-references"></a>**References**
<https://prplfoundationcloud.atlassian.net/browse/HAPM-71>

[PCF-1059](https://prplfoundationcloud.atlassian.net/browse/PCF-1059) - Getting issue details... STATUS 

<https://issues.broadband-forum.org/browse/DEV2DM-908>

<https://wiki.broadband-forum.org/display/BBF/TR-181%3A+Improved+process+and+system+monitoring#TR181:Improvedprocessandsystemmonitoring-Faultmonitoring>

Configuring code dumps and collecting crash information: <https://sigquit.wordpress.com/2009/03/13/the-core-pattern/>

Collection:

[HAPM-76](https://prplfoundationcloud.atlassian.net/browse/HAPM-76) - Getting issue details... STATUS 
# <a name="processfaultmonitor-architecture"></a>**Architecture**
![image](image/architecture.png)
# <a name="processfaultmonitor-implementation"></a>**Implementation**
Process fault monitor core dumps collection relies on kernel core\_pattern with pipe mechanism to a script to gather core dumps and all relevant information.

Upon starting the process will set /proc/sys/kernel/core\_pattern to |/usr/lib/amx-faultmonitor/amx-faultmonitor\_record.sh %p %s %t %P, its collection script.

Thus, in order, the script parameters will be: process pid, signal number, UNIX time of dump, pid of the process in its own namespace (useful for containerized applications).

Note default path of collection script is configurable through the main odl with installation\_path config.

Collection script is in the gitlab project here : <https://gitlab.com/prpl-foundation/components/core/plugins/faultmonitor/-/blob/main/scripts/amx-faultmonitor_record.sh?ref_type=heads>
## <a name="processfaultmonitor-datamodel"></a>**Data Model**
Point to auto generated documentation: (check if the job runs)
## <a name="processfaultmonitor-low-levelapi"></a>**Low-Level API**
N/A
## <a name="processfaultmonitor-api"></a>**API**
N/A
## <a name="processfaultmonitor-files"></a>**Files**
### <a name="processfaultmonitor-configurations"></a>**Configurations**
Component datamodel definition and default configuration is installed in /etc/amx/amx-faultmonitor
### <a name="processfaultmonitor-coredumpdirectorystructure"></a>**core dump directory structure**
By default in configuration the core dump directory points to /ext/faults/

There are 2 files by defaults:

- count: contains a simple integer of number of core dumps
- log: contains history of core dumps with the parameter passed on to amx-faultmonitor\_record.sh 
  Example:
```
  sequence, process pid, signal number, UNIX time of dump, command line
  0 5353 11 2024-08-26T20:09:39Z gmap-mod-upnp;-D;/etc/amx/gmap-client/modules/gmap-mod-upnp.odl;
  1 4743 11 2024-09-09T11:13:17Z tr181-device;-D;
```
Core dumps and related material from procfs will be stored in a /ext/faults/dump/%d/ directory where %d it the id of the dump.

Example:
```
root@prplOS:# ls -1 /ext/faults/dump/0/
core.gz                   --> zipped core dump file
fd-listing.txt            --> listing of /proc/<PID>/fd/ at time of the dump
fdinfo                    --> copy of /proc/<PID>/fdinfo at time of the dump
maps                      --> copy of /proc/<PID>/maps at time of the dump
smaps                     --> copy of /proc/<PID>/smaps at time of the dump
stat                      --> copy of /proc/<PID>/stat at time of the dump
statm                     --> copy of /proc/<PID>/statm at time of the dump
status                    --> copy of /proc/<PID>/status at time of the dump
wchan                     --> copy of /proc/<PID>/whan at time of the dump
```
## <a name="processfaultmonitor-firewall"></a>**Firewall**
N/A
## <a name="processfaultmonitor-dependantsanddependencies"></a>**Dependants and Dependencies**
### <a name="processfaultmonitor-dependants"></a>**Dependants**
none
### <a name="processfaultmonitor-dependencies"></a>**Dependencies**
FaultMonitor depends on the following libraries:

- **libsahtrace** is used for debugging traces
- **mod-dmext** is used for the regexp function in the odl file

FaultMonitor is an Ambiorix application and as such it has the following dependencies on Ambiorix libraries:

- **libamxa**
- **libamxb**
- **libamxc**
- **libamxd**
- **libamxo**
- **libamxp**
- **cap-ng**
## <a name="processfaultmonitor-configuration"></a>**Configuration**
- You can set default for MaxProcessFaultEntries , MinFreeSpace and StoragePath in following file:

<https://gitlab.com/prpl-foundation/components/core/plugins/faultmonitor/-/blob/main/odl/defaults.d/00_amx-faultmonitor_defaults.odl?ref_type=heads>

- Round Robin behavior for collecting core dumps:

It is possible to select a round-robin behavior for core dumps entries instead of a capping behavior (mandated by TR-181) through an odl configuration.

Details in: [PCF-1332](https://prplfoundationcloud.atlassian.net/browse/PCF-1332) 

For this auto\_delete = true; need to be set in the main component odl.
## <a name="processfaultmonitor-backup/restore,upgrade,reset"></a>**Backup/Restore, Upgrade, Reset**
Core dumps, and corresponding datamodel entries, are wiped out upon upgrade or reset.
## <a name="processfaultmonitor-webui"></a>**Web UI**
N/A
# <a name="processfaultmonitor-considerations"></a>**Considerations**
## <a name="processfaultmonitor-ipv6"></a>**IPv6**
N/A
## <a name="processfaultmonitor-packetacceleration"></a>**Packet Acceleration**
## <a name="processfaultmonitor-memoryusage"></a>**Memory Usage**
## <a name="processfaultmonitor-boottime"></a>**Boot Time**
N/A
## <a name="processfaultmonitor-security"></a>**Security**
Core dumps may contain privacy-sensitive and security-sensitive, information. The privacy-sensitive aspects may be subject to legal and regulatory rules, in addition to internal rules within the Operator.
## <a name="processfaultmonitor-remotemanagement"></a>**Remote Management**
## <a name="processfaultmonitor-operationalmonitoring"></a>**Operational Monitoring**
# <a name="processfaultmonitor-quality"></a>**Quality**
## <a name="processfaultmonitor-projectreferenceconfiguration"></a>**Project Reference Configuration**
## <a name="processfaultmonitor-build-timechecks"></a>**Build-time Checks**
## <a name="processfaultmonitor-run-timechecks"></a>**Run-time Checks**
## <a name="processfaultmonitor-unittests"></a>**Unit Tests**
<https://gitlab.com/prpl-foundation/components/core/plugins/faultmonitor/-/tree/main/test?ref_type=heads>
## <a name="processfaultmonitor-logginganddebugging"></a>**Logging and Debugging**
Logging is done through the sahtrace library machanism. See <https://gitlab.com/prpl-foundation/components/core/modules/mod-sahtrace/-/blob/main/README.md?ref_type=heads> .

Available traces for process monitor:
```
ProcessFaults.list\_trace\_zones() returned
[
    {
        faultmonitor = "200"
    }
]
```
As kernel crash logs will already appear by default in system logs. Faultmonitor won’t add an additional specific trace to log that a process crash occurred.

Enhancement of this section would be to write down implemented errors/warning messages and their meaning
## <a name="processfaultmonitor-functionaltests"></a>**Functional Tests**
## <a name="processfaultmonitor-citests"></a>**CI Tests**
Process fault monitor in CI in the main CRAM testbed:

<https://gitlab.com/prpl-foundation/prplos/prplos/-/blob/mf/mainline-3.1/.gitlab/tests/cram/generic/acceleration-plan-components/026-processfaults-monitor.t?ref_type=heads>

Principle of the testing is to cause a crash by sending a SIGSEGV to a dummy process and check that the core dump is properly collected.

As the CI also as a mechanism to collect core dumps at end of the testing some additional code is added to make sure those are kept if any crash were to happen before the component test.
## <a name="processfaultmonitor-certification"></a>**Certification**
# <a name="processfaultmonitor-designreviewdocumentation"></a>**Design Review Documentation**
