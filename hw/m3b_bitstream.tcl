# M3b: bitstream + XSA for m3_ll, only after the safety check passed in THIS Vivado session.
# Vivado Tcl console, right after guvenlik_kontrol.tcl printed "GUVENLIK: GECTI":
#   source -notrace C:/fpga/m3/m3b_bitstream.tcl
set proj_dir C:/fpga/m3_ll
if {![info exists ::guv_fail]} {
    error "Once guvenlik_kontrol.tcl calistirilmali (bu oturumda calistirilmamis)."
}
if {$::guv_fail} {
    error "Guvenlik kontrolu DURDUR dedi. Bitstream yazilmadi."
}
set prj [get_property NAME [current_project]]
if {$prj ne "m3_ll"} {
    error "Bu pencerede acik proje '$prj'. m3b yalnizca m3_ll projesinin penceresinde calisir."
}
if {![info exists ::guv_proj] || $::guv_proj ne "m3_ll"} {
    error "Guvenlik kontrolu bu pencerede m3_ll projesinde calismamis. Once bu pencerede guvenlik_kontrol.tcl."
}
launch_runs impl_1 -to_step write_bitstream -jobs 4
wait_on_run impl_1
set bit [glob -nocomplain $proj_dir/m3_ll.runs/impl_1/*.bit]
if {[llength $bit] == 0} { error "Bitstream olusmadi, see $proj_dir/m3_ll.runs/impl_1/runme.log" }
write_hw_platform -fixed -include_bit -force -file $proj_dir/system_wrapper.xsa
puts "M3b OK: $bit"
puts "XSA: $proj_dir/system_wrapper.xsa  (Vitis'te yeni platform arty_ll bundan yapilacak)"
