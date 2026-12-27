# xsdb run.tcl  -> karti ayarlar, oyunu yukler ve baslatir
set d [file normalize [file dirname [info script]]]/prebuilt
foreach f {cop_adam.bit ps7_init.tcl cop_adam.elf} {
    if {![file exists $d/$f]} { puts "EKSIK: $d/$f  (once ./1_derle.sh)"; exit 1 }
}
connect
after 1000
targets -set -nocase -filter {name =~ "APU*"}
rst -system
after 1000
targets -set -nocase -filter {name =~ "xc7z020*"}
fpga -file $d/cop_adam.bit
targets -set -nocase -filter {name =~ "APU*"}
source $d/ps7_init.tcl
ps7_init
ps7_post_config
targets -set -nocase -filter {name =~ "*Cortex-A9*#0"}
catch {stop}
dow $d/cop_adam.elf
con
puts "Cop adamlar iceride."
exit
