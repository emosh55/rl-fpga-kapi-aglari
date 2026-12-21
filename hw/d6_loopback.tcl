# D6: Arty Z7-10, PS7 + two AXI-Lite loopback IPs (contract section 7).
#   lb_w2 (W = 2, CartPole) at 0x43C0_0000
#   lb_w3 (W = 3, Acrobot)  at 0x43C1_0000
# One bitstream serves both measurements (results/loopback_W2.csv, _W3.csv).
#
# This script stops after routing. It does NOT write a bitstream.
# Order in the Vivado Tcl console:
#   1. source -notrace C:/fpga/d6_loopback.tcl      (build + implement, about 5-10 min)
#   2. source -notrace C:/fpga/guvenlik_kontrol.tcl (must end with "GUVENLIK: GECTI")
#   3. source -notrace C:/fpga/d6b_bitstream.tcl    (bitstream + XSA, refuses without GECTI)
# Needs C:/fpga/axi_loopback.vhd (hw/ip/loopback/axi_loopback.vhd in the repo).
set src_dir  C:/fpga
set proj_dir C:/fpga/d6_lb
set vhd      $src_dir/axi_loopback.vhd
if {![file exists $vhd]} { error "Bulunamadi: $vhd  (axi_loopback.vhd dosyasini C:\\fpga'ya koyun)" }

create_project d6_lb $proj_dir -part xc7z010clg400-1 -force
set_property board_part digilentinc.com:arty-z7-10:part0:1.1 [current_project]
set_property target_language VHDL [current_project]
add_files -norecurse $vhd
update_compile_order -fileset sources_1

create_bd_design "system"
create_bd_cell -type ip -vlnv xilinx.com:ip:processing_system7:5.5 ps7
apply_bd_automation -rule xilinx.com:bd_rule:processing_system7 \
    -config {make_external "FIXED_IO, DDR" apply_board_preset "1" Master "Disable" Slave "Disable"} \
    [get_bd_cells ps7]
# Same PS settings as d3_ps (board preset): CPU 650 MHz, FCLK0 100 MHz, M_AXI_GP0 on.

create_bd_cell -type module -reference axi_loopback lb_w2
set_property CONFIG.W 2 [get_bd_cells lb_w2]
create_bd_cell -type module -reference axi_loopback lb_w3
set_property CONFIG.W 3 [get_bd_cells lb_w3]

# Interconnect, processor reset and FCLK0 clock for both slaves
foreach s {lb_w2 lb_w3} {
    apply_bd_automation -rule xilinx.com:bd_rule:axi4 \
        -config {Clk_master {/ps7/FCLK_CLK0 (100 MHz)} Clk_slave {Auto} Clk_xbar {Auto} \
                 Master {/ps7/M_AXI_GP0} Slave "/$s/S_AXI" ddr_seg {Auto} \
                 intc_ip {Auto} master_apm {0}} \
        [get_bd_intf_pins $s/S_AXI]
}

# Fixed addresses (the C program uses these numbers). Move both out of the way
# first so the two segments never overlap while they are being placed.
assign_bd_address
proc lb_seg {s} {
    set seg [get_bd_addr_segs -of_objects [get_bd_addr_spaces ps7/Data] -filter "NAME =~ *${s}*"]
    if {[llength $seg] != 1} { error "$s icin adres segmenti bulunamadi: '$seg'" }
    return $seg
}
set_property offset 0x43D00000 [lb_seg lb_w2]
set_property offset 0x43E00000 [lb_seg lb_w3]
set_property offset 0x43C00000 [lb_seg lb_w2]
set_property offset 0x43C10000 [lb_seg lb_w3]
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
    error "impl_1 failed, see $proj_dir/d6_lb.runs/impl_1/runme.log"
}
open_run impl_1
puts "== Kaynak kullanimi (LUT / FF)"
puts [report_utilization -return_string -hierarchical -hierarchical_depth 1]
puts "D6 OK: tasarim yerlesti. Simdi: source -notrace C:/fpga/guvenlik_kontrol.tcl"
