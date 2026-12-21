# M3: Arty Z7-10, PS7 + iki LunarLander kapi agi IP'si (gen/gen_vhdl.py; W=4, 4 eylem;
# sozlesme madde 7 + 0x18 = puan0 | puan1<<16, 0x1C = puan2 | puan3<<16). Adresler gen/gen_m3.py ile ayni.
#   gn_ll256  axi_gn_ll_g2x256t8_s0    (LunarLander 2x256 tau 8,   503 kapi) 0x43C0_0000
#   gn_ll1024 axi_gn_ll_g2x1024t16_s0  (LunarLander 2x1024 tau 16, 2009 kapi) 0x43C1_0000
# Yeni proje m3_ll; eski M2 projesine dokunmaz. Bu betik routing'den sonra durur, bitstream YAZMAZ.
# Vivado'yu yeni acin (tek pencere, baska proje acik olmasin). Tcl konsolunda sirayla:
#   1. source -notrace C:/fpga/m3/m3_lunar.tcl          (kurulum + uygulama, 10-20 dk)
#   2. source -notrace C:/fpga/m3/guvenlik_kontrol.tcl  ("GUVENLIK: GECTI" ile bitmeli)
#   3. source -notrace C:/fpga/m3/m3b_bitstream.tcl     (bitstream + XSA, GECTI olmadan reddeder)
set src_dir  C:/fpga/m3
set proj_dir C:/fpga/m3_ll
set ips {
    gn_ll256  axi_gn_ll_g2x256t8_s0   0x43C00000
    gn_ll1024 axi_gn_ll_g2x1024t16_s0 0x43C10000
}
foreach {cell ent addr} $ips {
    if {![file exists $src_dir/$ent.vhd]} { error "Bulunamadi: $src_dir/$ent.vhd (m3_vivado.zip'i C:\\fpga\\m3'e acin)" }
}

create_project m3_ll $proj_dir -part xc7z010clg400-1 -force
set_property board_part digilentinc.com:arty-z7-10:part0:1.1 [current_project]
set_property target_language VHDL [current_project]
foreach {cell ent addr} $ips { add_files -norecurse $src_dir/$ent.vhd }
update_compile_order -fileset sources_1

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
proc gn_seg {s} {
    set seg [get_bd_addr_segs -of_objects [get_bd_addr_spaces ps7/Data] -filter "NAME =~ *${s}*"]
    if {[llength $seg] != 1} { error "$s icin adres segmenti bulunamadi: '$seg'" }
    return $seg
}
# once hepsini yoldan cek (cakisma olmasin), sonra sabit adreslere koy
set tmp 0x43D00000
foreach {cell ent addr} $ips { set_property offset $tmp [gn_seg $cell]; set tmp [format 0x%X [expr {$tmp + 0x100000}]] }
foreach {cell ent addr} $ips { set_property offset $addr [gn_seg $cell] }
validate_bd_design
save_bd_design

puts "== Adres haritasi"
foreach seg [get_bd_addr_segs -of_objects [get_bd_addr_spaces ps7/Data]] {
    puts [format "  %-40s offset=%s range=%s" $seg [get_property OFFSET $seg] [get_property RANGE $seg]]
}

set wrapper [make_wrapper -files [get_files system.bd] -top]
add_files -norecurse $wrapper
set_property top system_wrapper [current_fileset]
update_compile_order -fileset sources_1

launch_runs impl_1 -to_step route_design -jobs 4
wait_on_run impl_1
if {[get_property PROGRESS [get_runs impl_1]] != "100%"} {
    error "impl_1 basarisiz, bakin: $proj_dir/m3_ll.runs/impl_1/runme.log"
}
open_run impl_1
puts "== Kaynak kullanimi (her IP icin LUT / FF)"
puts [report_utilization -return_string -hierarchical -hierarchical_depth 2]
puts "M3 OK: tasarim yerlesti. Simdi: source -notrace C:/fpga/m3/guvenlik_kontrol.tcl"
