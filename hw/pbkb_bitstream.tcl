# pbk b: bitstream + XSA (Pendubot 8 bit 64 hls4ml IP), yalnizca guvenlik kontrolu BU Vivado oturumunda gectiyse.
# Vivado Tcl kabugunda, guvenlik_kontrol.tcl "GUVENLIK: GECTI" yazdiktan hemen sonra:
#   source -notrace C:/fpga/pbv/pbkb_bitstream.tcl   (64x32: C:/fpga/pbv2/..., proje pbk_proje.txt'den)
set src_dir [file dirname [file normalize [info script]]]
set proj_ad pbk
if {[file exists $src_dir/pbk_proje.txt]} {
    set f [open $src_dir/pbk_proje.txt r]; set proj_ad [string trim [read $f]]; close $f
}
set proj_dir C:/fpga/$proj_ad
if {![info exists ::guv_fail]} {
    error "Once guvenlik_kontrol.tcl calistirilmali (bu oturumda calistirilmamis)."
}
if {$::guv_fail} {
    error "Guvenlik kontrolu DURDUR dedi. Bitstream yazilmadi."
}
set prj [get_property NAME [current_project]]
if {$prj ne $proj_ad} {
    error "Bu pencerede acik proje '$prj'. Bu betik yalnizca $proj_ad projesinde calisir."
}
if {![info exists ::guv_proj] || $::guv_proj ne $proj_ad} {
    error "Guvenlik kontrolu bu pencerede $proj_ad projesinde calismamis. Once bu pencerede guvenlik_kontrol.tcl."
}
launch_runs impl_1 -to_step write_bitstream -jobs 4
wait_on_run impl_1
set bit [glob -nocomplain $proj_dir/$proj_ad.runs/impl_1/*.bit]
if {[llength $bit] == 0} { error "Bitstream olusmadi, bakin: $proj_dir/$proj_ad.runs/impl_1/runme.log" }
write_hw_platform -fixed -include_bit -force -file $proj_dir/system_wrapper.xsa
puts "PBKB OK: $bit"
puts "XSA: $proj_dir/system_wrapper.xsa  (Vitis'te yeni platform bundan: pbk -> arty_pbk, pbk2 -> arty_pbk2)"
