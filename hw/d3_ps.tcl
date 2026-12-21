# D3: Arty Z7-10, PS only (ZYNQ7) -> bitstream + XSA for Vitis Hello World
# Run in Vivado Tcl console:  source C:/fpga/d3_ps.tcl
set proj_dir C:/fpga/d3_ps
create_project d3_ps $proj_dir -part xc7z010clg400-1 -force
set_property board_part digilentinc.com:arty-z7-10:part0:1.1 [current_project]

create_bd_design "system"
create_bd_cell -type ip -vlnv xilinx.com:ip:processing_system7:5.5 ps7
apply_bd_automation -rule xilinx.com:bd_rule:processing_system7 \
    -config {make_external "FIXED_IO, DDR" apply_board_preset "1" Master "Disable" Slave "Disable"} \
    [get_bd_cells ps7]
# GP0 stays enabled for the AXI-Lite core later; give it a clock now
connect_bd_net [get_bd_pins ps7/FCLK_CLK0] [get_bd_pins ps7/M_AXI_GP0_ACLK]
validate_bd_design
save_bd_design

set wrapper [make_wrapper -files [get_files system.bd] -top]
add_files -norecurse $wrapper
set_property top system_wrapper [current_fileset]
update_compile_order -fileset sources_1

launch_runs impl_1 -to_step write_bitstream -jobs 4
wait_on_run impl_1
if {[get_property PROGRESS [get_runs impl_1]] != "100%"} {
    error "impl_1 failed, see $proj_dir/d3_ps.runs/impl_1/runme.log"
}
write_hw_platform -fixed -include_bit -force -file $proj_dir/system_wrapper.xsa
puts "D3 OK: $proj_dir/system_wrapper.xsa"
