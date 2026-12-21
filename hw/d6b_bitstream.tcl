# D6b: bitstream + XSA for d6_lb, only after the safety check passed in THIS Vivado session.
# Vivado Tcl console, right after guvenlik_kontrol.tcl printed "GUVENLIK: GECTI":
#   source -notrace C:/fpga/d6b_bitstream.tcl
set proj_dir C:/fpga/d6_lb
if {![info exists ::guv_fail]} {
    error "Once guvenlik_kontrol.tcl calistirilmali (bu oturumda calistirilmamis)."
}
if {$::guv_fail} {
    error "Guvenlik kontrolu DURDUR dedi. Bitstream yazilmadi."
}
set prj [get_property NAME [current_project]]
if {$prj ne "d6_lb"} {
    error "Bu pencerede acik proje '$prj'. d6b yalnizca d6_lb projesinin penceresinde calisir."
}
if {![info exists ::guv_proj] || $::guv_proj ne "d6_lb"} {
    error "Guvenlik kontrolu bu pencerede d6_lb projesinde calismamis. Once bu pencerede guvenlik_kontrol.tcl."
}
launch_runs impl_1 -to_step write_bitstream -jobs 4
wait_on_run impl_1
set bit [glob -nocomplain $proj_dir/d6_lb.runs/impl_1/*.bit]
if {[llength $bit] == 0} { error "Bitstream olusmadi, see $proj_dir/d6_lb.runs/impl_1/runme.log" }
write_hw_platform -fixed -include_bit -force -file $proj_dir/system_wrapper.xsa
puts "D6b OK: $bit"
puts "XSA: $proj_dir/system_wrapper.xsa  (Vitis'te yeni platform arty_lb bundan yapilacak)"
