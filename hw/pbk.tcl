# Pendubot 8 bit 64 noronlu ag FPGA'da: Arty Z7-10, PS7 + tek IP (AXI-Lite kabugu gen/gen_pbk.py; cekirdek ya
# Vitis HLS 2024.1 ya da elle yazilmis Verilog, gen/gen_mlp_v.py) @0x43C0_0000. Cekirdek cesidi pbk_etiket.txt'de (sentez tablosundan kurala gore secildi,
# docs/pb_hls_tahmin.md). Yeni proje C:/fpga/pbk (betigin yaninda pbk_proje.txt varsa C:/fpga/<onun icerigi>, ornek
# pbk2 = 64x32 cekirdegi); eski projelere dokunmaz.
# Once C:\fpga\pb icinde sentez_hepsi.bat calismis olmali (cekirdeklerin Verilog'u), sonra pbk_vivado.zip C:\fpga'ya acilir.
# 1. adim: IP gercek HLS cekirdegiyle 400 altin vektorde benzetilir (xsim); KALDI derse betik durur.
# 2. adim: blok tasarim + routing. Bitstream YAZMAZ.
# Vivado GUI degil, Tcl kabugu (PowerShell: cd C:\fpga\pbv; C:\Xilinx\Vivado\2024.1\bin\vivado.bat -mode tcl). Sirayla:
#   1. source -notrace C:/fpga/pbv/pbk.tcl                (benzetim + uygulama)
#   2. source -notrace C:/fpga/pbv/guvenlik_kontrol.tcl   ("GUVENLIK: GECTI" ile bitmeli)
#   3. source -notrace C:/fpga/pbv/pbkb_bitstream.tcl     (bitstream + XSA, GECTI olmadan reddeder)
# Kaynak klasor = bu betigin klasoru (elle yazilmis cekirdek icin C:/fpga/pbv; 64x32 icin C:/fpga/pbv2).
set src_dir  [file dirname [file normalize [info script]]]
set proj_ad pbk
if {[file exists $src_dir/pbk_proje.txt]} {
    set f [open $src_dir/pbk_proje.txt r]; set proj_ad [string trim [read $f]]; close $f
}
set proj_dir C:/fpga/$proj_ad
set f [open $src_dir/pbk_etiket.txt r]; set tag [string trim [read $f]]; close $f
set mod hk_$tag
# Elle yazilmis cekirdek (gen/gen_mlp_v.py, tek dosya hk_<etiket>.v) betigin yanindaysa o kullanilir, HLS gerekmez.
if {[file exists $src_dir/$mod.v]} {
    set vdir $src_dir
    set vs [list $src_dir/$mod.v]
} else {
    set vdir $src_dir/$tag/${mod}_prj/solution1/syn/verilog
    set vs [lsort [glob -nocomplain -directory $vdir *.v]]
}
if {[llength $vs] == 0} { error "Cekirdek Verilog'u yok: $vdir (once C:\\fpga\\pb icinde .\\sentez_hepsi.bat)" }
foreach f [list $src_dir/axi_pbk_$tag.v $src_dir/tb_pbk_$tag.v] {
    if {![file exists $f]} { error "Bulunamadi: $f (pbk_vivado.zip'i C:\\fpga'ya acin)" }
}
puts "== Cekirdek: $mod ([llength $vs] Verilog dosyasi)"

# Cekirdegin kopyasi: Resource stratejisinde agirliklar ROM'da, Verilog .dat dosyalarini $readmemh ile goreli yoldan okur.
# Benzetim ve sentez baska klasorde calistigi icin yollar mutlak yola cevrilir.
set kdir $src_dir/${tag}_kopya
file delete -force $kdir
file mkdir $kdir
set dats [glob -nocomplain -directory $vdir *.dat]
foreach f $dats { file copy -force $f $kdir }
set vfiles {}
set npatch 0
foreach f $vs {
    set h [open $f r]; set t [read $h]; close $h
    set n [regsub -all {\$readmemh\("(?:\./)?([^"/]+)"} $t "\$readmemh(\"$kdir/\\1\"" t]
    incr npatch $n
    set o $kdir/[file tail $f]
    set h [open $o w]; puts -nonewline $h $t; close $h
    lappend vfiles $o
}
puts "== Cekirdek kopyasi $kdir: [llength $dats] .dat, $npatch \$readmemh yolu mutlak yapildi"
if {[llength $dats] > 0 && $npatch == 0} { error "ROM dosyalari var ama \$readmemh satiri bulunamadi. Ciktiyi inceleyin." }
foreach f $dats {
    if {![file exists $kdir/[file tail $f]]} { error "Kopyalanamadi: $f" }
}
lappend vfiles $src_dir/axi_pbk_$tag.v

catch {close_sim -force}
catch {close_project}
create_project $proj_ad $proj_dir -part xc7z010clg400-1 -force
set_property board_part digilentinc.com:arty-z7-10:part0:1.1 [current_project]
set_property target_language Verilog [current_project]
add_files -norecurse $vfiles
add_files -fileset sim_1 -norecurse $src_dir/tb_pbk_$tag.v
catch {update_compile_order -fileset sources_1}

# 1. benzetim: gercek cekirdek + kabuk, altin vektorler testbench'e gomulu
set_property -name {xsim.simulate.runtime} -value {all} -objects [get_filesets sim_1]
set_property top tb_pbk_$tag [get_filesets sim_1]
set_property top_lib xil_defaultlib [get_filesets sim_1]
catch {update_compile_order -fileset sim_1}
set lf $proj_dir/$proj_ad.sim/sim_1/behav/xsim/simulate.log
catch {file delete -force $lf}
if {[catch {launch_simulation -simset sim_1 -mode behavioral} e]} { puts "UYARI (yok sayildi, log kontrol ediliyor): $e" }
catch {close_sim -force}
if {![file exists $lf]} { error "tb_pbk_$tag benzetimi calismadi (simulate.log yok). Ciktiyi inceleyin." }
set f [open $lf r]; set log [read $f]; close $f
if {![regexp "TB_SONUC axi_pbk_$tag:\[^\n\]*" $log satir]} { error "tb_pbk_$tag sonuc satiri yok, bakin: $lf" }
puts "== $satir"
if {![string match "*GECTI*" $satir]} { error "Benzetim KALDI ($tag). Durdu; ciktiyi inceleyin." }

# 2. blok tasarim
create_bd_design "system"
create_bd_cell -type ip -vlnv xilinx.com:ip:processing_system7:5.5 ps7
apply_bd_automation -rule xilinx.com:bd_rule:processing_system7 \
    -config {make_external "FIXED_IO, DDR" apply_board_preset "1" Master "Disable" Slave "Disable"} \
    [get_bd_cells ps7]
create_bd_cell -type module -reference axi_pbk_$tag pbk
apply_bd_automation -rule xilinx.com:bd_rule:axi4 \
    -config {Clk_master {/ps7/FCLK_CLK0 (100 MHz)} Clk_slave {Auto} Clk_xbar {Auto} \
             Master {/ps7/M_AXI_GP0} Slave "/pbk/S_AXI" ddr_seg {Auto} \
             intc_ip {Auto} master_apm {0}} \
    [get_bd_intf_pins pbk/S_AXI]
assign_bd_address
set seg [get_bd_addr_segs -of_objects [get_bd_addr_spaces ps7/Data] -filter "NAME =~ *pbk*"]
if {[llength $seg] != 1} { error "pbk icin adres segmenti bulunamadi: '$seg'" }
set_property offset 0x43C00000 $seg
validate_bd_design
save_bd_design
puts "== Adres haritasi"
foreach s [get_bd_addr_segs -of_objects [get_bd_addr_spaces ps7/Data]] {
    puts [format "  %-40s offset=%s range=%s" $s [get_property OFFSET $s] [get_property RANGE $s]]
}
set wrapper [make_wrapper -files [get_files system.bd] -top]
add_files -norecurse $wrapper
set_property top system_wrapper [current_fileset]
catch {update_compile_order -fileset sources_1}

launch_runs impl_1 -to_step route_design -jobs 4
wait_on_run impl_1
if {[get_property PROGRESS [get_runs impl_1]] != "100%"} {
    error "impl_1 basarisiz, bakin: $proj_dir/$proj_ad.runs/impl_1/runme.log"
}
open_run impl_1
puts "== Kaynak kullanimi (IP icin LUT / FF / DSP / BRAM)"
puts [report_utilization -return_string -hierarchical -hierarchical_depth 2]
set p [get_timing_paths -max_paths 1 -nworst 1 -setup]
set wns [get_property SLACK $p]
set h [get_timing_paths -max_paths 1 -nworst 1 -hold]
set whs [get_property SLACK $h]
set ndsp [llength [get_cells -hier -filter {REF_NAME =~ DSP48*}]]
set nlut [llength [get_cells -hier -filter {PRIMITIVE_GROUP == LUT}]]
puts "== OZET $tag: DSP $ndsp, LUT hucresi $nlut, WNS $wns ns, WHS $whs ns"
if {$wns < 0 || $whs < 0} { error "Zamanlama tutmadi (WNS $wns, WHS $whs). Durdu; ciktiyi inceleyin." }
puts "== $satir"
puts "PBK OK: tasarim yerlesti ($tag, proje $proj_ad). Simdi: source -notrace $src_dir/guvenlik_kontrol.tcl"
