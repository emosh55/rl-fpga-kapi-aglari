# H3 kart: Arty Z7-10, PS7 + dort hls4ml klasik ag IP'si (AXI-Lite kabugu gen/gen_hk.py, cekirdek Vitis HLS 2024.1).
#   hk_cp_lin4  CartPole lin b4        W=1  0x43C0_0000
#   hk_ac_lin4  Acrobot lin b4         W=2  0x43C1_0000
#   hk_ll_lin4  LunarLander lin b4     W=2  0x43C2_0000
#   hk_ll_32    LunarLander 32 b8 MLP  W=2  0x43C3_0000
# Once C:\fpga\hk icinde hls_hepsi.bat calismis olmali (cekirdeklerin Verilog'u). Yeni proje h3_hk; eski projelere dokunmaz.
# 1. adim: her IP gercek HLS cekirdegiyle 200 altin vektorde benzetilir (xsim); biri KALDI derse betik durur.
# 2. adim: blok tasarim + routing. Bitstream YAZMAZ.
# Vivado'yu yeni acin (tek pencere, baska proje acik olmasin). Tcl konsolunda sirayla:
#   1. source -notrace C:/fpga/hk/h3_hk.tcl              (benzetim + uygulama, 15-30 dk)
#   2. source -notrace C:/fpga/hk/guvenlik_kontrol.tcl   ("GUVENLIK: GECTI" ile bitmeli)
#   3. source -notrace C:/fpga/hk/h3b_bitstream.tcl      (bitstream + XSA, GECTI olmadan reddeder)
set src_dir  C:/fpga/hk
set proj_dir C:/fpga/h3_hk
set ips {
    hk_cp_lin4 cp_lin4 0x43C00000
    hk_ac_lin4 ac_lin4 0x43C10000
    hk_ll_lin4 ll_lin4 0x43C20000
    hk_ll_32   ll_32   0x43C30000
}
set vfiles {}
foreach {cell tag addr} $ips {
    set vdir $src_dir/$tag/${cell}_prj/solution1/syn/verilog
    set vs [glob -nocomplain -directory $vdir *.v]
    if {[llength $vs] == 0} { error "Cekirdek Verilog'u yok: $vdir (once C:\\fpga\\hk icinde .\\hls_hepsi.bat)" }
    if {[llength [glob -nocomplain -directory $vdir *.dat]]} { error "$vdir icinde .dat var; bu betik ROM beklemiyor, betigi kontrol edin" }
    foreach f [list $src_dir/axi_hk_$tag.v $src_dir/tb_hk_$tag.v] {
        if {![file exists $f]} { error "Bulunamadi: $f (hk.zip'i C:\\fpga'ya acin)" }
    }
    lappend vfiles {*}$vs $src_dir/axi_hk_$tag.v
}

catch {close_sim -force}
catch {close_project}
create_project h3_hk $proj_dir -part xc7z010clg400-1 -force
set_property board_part digilentinc.com:arty-z7-10:part0:1.1 [current_project]
set_property target_language Verilog [current_project]
add_files -norecurse $vfiles
foreach {cell tag addr} $ips { add_files -fileset sim_1 -norecurse $src_dir/tb_hk_$tag.v }
catch {update_compile_order -fileset sources_1}

# 1. benzetim: gercek cekirdek + kabuk, altin vektorler testbench'e gomulu (gen/gen_hk.py)
set_property -name {xsim.simulate.runtime} -value {all} -objects [get_filesets sim_1]
set sonuc {}
foreach {cell tag addr} $ips {
    set_property top tb_hk_$tag [get_filesets sim_1]
    set_property top_lib xil_defaultlib [get_filesets sim_1]
    catch {update_compile_order -fileset sim_1}
    # Windows GUI'de arka plan ayristiricisi ara sira "Spawn failed" verir ve benzetim basarili olsa bile
    # launch_simulation hata dondurur. Bu yuzden hata yakalanir; karar TAZE simulate.log'daki bu IP'nin satirina gore.
    set lf $proj_dir/h3_hk.sim/sim_1/behav/xsim/simulate.log
    catch {file delete -force $lf}
    if {[catch {launch_simulation -simset sim_1 -mode behavioral} e]} { puts "UYARI (yok sayildi, log kontrol ediliyor): $e" }
    catch {close_sim -force}
    if {![file exists $lf]} { error "tb_hk_$tag benzetimi calismadi (simulate.log yok). Ciktiyi inceleyin." }
    set f [open $lf r]; set log [read $f]; close $f
    if {![regexp "TB_SONUC axi_hk_$tag:\[^\n\]*" $log satir]} { error "tb_hk_$tag sonuc satiri yok, bakin: $lf" }
    puts "== $satir"
    lappend sonuc $satir
    if {![string match "*GECTI*" $satir]} { error "Benzetim KALDI ($tag). Durdu; ciktiyi inceleyin." }
}
puts "== BENZETIM: 4/4 GECTI"

# 2. blok tasarim
create_bd_design "system"
create_bd_cell -type ip -vlnv xilinx.com:ip:processing_system7:5.5 ps7
apply_bd_automation -rule xilinx.com:bd_rule:processing_system7 \
    -config {make_external "FIXED_IO, DDR" apply_board_preset "1" Master "Disable" Slave "Disable"} \
    [get_bd_cells ps7]
foreach {cell tag addr} $ips {
    create_bd_cell -type module -reference axi_hk_$tag $cell
    apply_bd_automation -rule xilinx.com:bd_rule:axi4 \
        -config {Clk_master {/ps7/FCLK_CLK0 (100 MHz)} Clk_slave {Auto} Clk_xbar {Auto} \
                 Master {/ps7/M_AXI_GP0} Slave "/$cell/S_AXI" ddr_seg {Auto} \
                 intc_ip {Auto} master_apm {0}} \
        [get_bd_intf_pins $cell/S_AXI]
}
assign_bd_address
proc hk_seg {s} {
    set seg [get_bd_addr_segs -of_objects [get_bd_addr_spaces ps7/Data] -filter "NAME =~ *${s}*"]
    if {[llength $seg] != 1} { error "$s icin adres segmenti bulunamadi: '$seg'" }
    return $seg
}
# once hepsini yoldan cek (cakisma olmasin), sonra sabit adreslere koy
set tmp 0x43D00000
foreach {cell tag addr} $ips { set_property offset $tmp [hk_seg $cell]; set tmp [format 0x%X [expr {$tmp + 0x100000}]] }
foreach {cell tag addr} $ips { set_property offset $addr [hk_seg $cell] }
validate_bd_design
save_bd_design

puts "== Adres haritasi"
foreach seg [get_bd_addr_segs -of_objects [get_bd_addr_spaces ps7/Data]] {
    puts [format "  %-40s offset=%s range=%s" $seg [get_property OFFSET $seg] [get_property RANGE $seg]]
}
set wrapper [make_wrapper -files [get_files system.bd] -top]
add_files -norecurse $wrapper
set_property top system_wrapper [current_fileset]
catch {update_compile_order -fileset sources_1}

launch_runs impl_1 -to_step route_design -jobs 4
wait_on_run impl_1
if {[get_property PROGRESS [get_runs impl_1]] != "100%"} {
    error "impl_1 basarisiz, bakin: $proj_dir/h3_hk.runs/impl_1/runme.log"
}
open_run impl_1
puts "== Kaynak kullanimi (her IP icin LUT / FF)"
puts [report_utilization -return_string -hierarchical -hierarchical_depth 2]
foreach s $sonuc { puts "== $s" }
puts "H3_HK OK: tasarim yerlesti. Simdi: source -notrace C:/fpga/hk/guvenlik_kontrol.tcl"
