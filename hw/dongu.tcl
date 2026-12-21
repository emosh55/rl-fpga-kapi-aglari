# Yonga ustu dongu: Arty Z7-10, PS7 + iki dongu IP'si (gen/gen_dongu.py). Her IP CartPole fizigini
# (sabit noktali, gen/fizik_sabit.py), termometreyi, kapi agini ve bolum denetcisini PL'de calistirir.
#   dg_cp32   axi_dongu_cp_g2x32t3_s0   (2x32 t3, yeten en kucuk ag)  0x43C0_0000
#   dg_cp128  axi_dongu_cp_g2x128t8_s0  (2x128 t8, M2/HIL agi)        0x43C1_0000
# GHDL ile bulutta 2 x 120 bolum bit bit dogrulandi (Vivado benzetimi yok; ~7 s/bolum surerdi).
# Vivado'yu Tcl kipinde acin (GUI'deki "Spawn failed" hatasi olmasin). PowerShell'de:
#   cd C:\fpga\dongu
#   C:\Xilinx\Vivado\2024.1\bin\vivado.bat -mode tcl
# Acilan Vivado% isaretinde sirayla:
#   1. source -notrace C:/fpga/dongu/dongu.tcl             (kurulum + uygulama, 10-20 dk)
#   2. source -notrace C:/fpga/dongu/guvenlik_kontrol.tcl  ("GUVENLIK: GECTI" ile bitmeli)
#   3. source -notrace C:/fpga/dongu/dongu_b_bitstream.tcl (bitstream + XSA, GECTI olmadan reddeder)
set src_dir  C:/fpga/dongu
set proj_dir C:/fpga/dongu_dg
set ips {
    dg_cp32  axi_dongu_cp_g2x32t3_s0  0x43C00000
    dg_cp128 axi_dongu_cp_g2x128t8_s0 0x43C10000
}
foreach {cell ent addr} $ips {
    if {![file exists $src_dir/$ent.vhd]} { error "Bulunamadi: $src_dir/$ent.vhd (dongu_vivado.zip'i C:\\fpga\\dongu'ya acin)" }
}

catch {close_sim -force}
catch {close_project}
create_project dongu_dg $proj_dir -part xc7z010clg400-1 -force
set_property board_part digilentinc.com:arty-z7-10:part0:1.1 [current_project]
set_property target_language VHDL [current_project]
foreach {cell ent addr} $ips { add_files -norecurse $src_dir/$ent.vhd }
catch {update_compile_order -fileset sources_1}

create_bd_design "system"
create_bd_cell -type ip -vlnv xilinx.com:ip:processing_system7:5.5 ps7
apply_bd_automation -rule xilinx.com:bd_rule:processing_system7 \
    -config {make_external "FIXED_IO, DDR" apply_board_preset "1" Master "Disable" Slave "Disable"} \
    [get_bd_cells ps7]
foreach {cell ent addr} $ips {
    create_bd_cell -type module -reference $ent $cell
    apply_bd_automation -rule xilinx.com:bd_rule:axi4 \
        -config {Clk_master {/ps7/FCLK_CLK0 (100 MHz)} Clk_slave {Auto} Clk_xbar {Auto} \
                 Master {/ps7/M_AXI_GP0} Slave "/$cell/S_AXI" ddr_seg {Auto} \
                 intc_ip {Auto} master_apm {0}} \
        [get_bd_intf_pins $cell/S_AXI]
}
assign_bd_address
proc dg_seg {s} {
    set seg [get_bd_addr_segs -of_objects [get_bd_addr_spaces ps7/Data] -filter "NAME =~ *${s}*"]
    if {[llength $seg] != 1} { error "$s icin adres segmenti bulunamadi: '$seg'" }
    return $seg
}
set tmp 0x43D00000
foreach {cell ent addr} $ips { set_property offset $tmp [dg_seg $cell]; set tmp [format 0x%X [expr {$tmp + 0x100000}]] }
foreach {cell ent addr} $ips { set_property offset $addr [dg_seg $cell] }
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
    error "impl_1 basarisiz, bakin: $proj_dir/dongu_dg.runs/impl_1/runme.log"
}
open_run impl_1
puts "== Kaynak kullanimi (her IP icin LUT / FF / DSP)"
puts [report_utilization -return_string -hierarchical -hierarchical_depth 2]
set wns [get_property SLACK [get_timing_paths -max_paths 1 -nworst 1 -setup]]
set whs [get_property SLACK [get_timing_paths -max_paths 1 -nworst 1 -hold]]
puts "== Zamanlama: WNS $wns ns, WHS $whs ns (ikisi de >= 0 olmali)"
puts "DONGU OK: tasarim yerlesti. Simdi: source -notrace C:/fpga/dongu/guvenlik_kontrol.tcl"
