# M2b: bitstream + XSA for m2_gn, only after the safety check passed in THIS Vivado session.
# Vivado Tcl console, right after guvenlik_kontrol.tcl printed "GUVENLIK: GECTI":
#   source -notrace C:/fpga/m2/m2b_bitstream.tcl
set proj_dir C:/fpga/m2_gn
if {![info exists ::guv_fail]} {
    error "Once guvenlik_kontrol.tcl calistirilmali (bu oturumda calistirilmamis)."
}
if {$::guv_fail} {
    error "Guvenlik kontrolu DURDUR dedi. Bitstream yazilmadi."
}
set prj [get_property NAME [current_project]]
if {$prj ne "m2_gn"} {
    error "Bu pencerede acik proje '$prj'. m2b yalnizca m2_gn projesinin penceresinde calisir."
}
if {![info exists ::guv_proj] || $::guv_proj ne "m2_gn"} {
    error "Guvenlik kontrolu bu pencerede m2_gn projesinde calismamis. Once bu pencerede guvenlik_kontrol.tcl."
}
launch_runs impl_1 -to_step write_bitstream -jobs 4
wait_on_run impl_1
set bit [glob -nocomplain $proj_dir/m2_gn.runs/impl_1/*.bit]
if {[llength $bit] == 0} { error "Bitstream olusmadi, see $proj_dir/m2_gn.runs/impl_1/runme.log" }
write_hw_platform -fixed -include_bit -force -file $proj_dir/system_wrapper.xsa
puts "M2b OK: $bit"
puts "XSA: $proj_dir/system_wrapper.xsa  (Vitis'te yeni platform arty_gn bundan yapilacak)"
