
 PARAMETER VERSION = 2.2.0


BEGIN OS
 PARAMETER OS_NAME = device_tree
 PARAMETER PROC_INSTANCE = ps7_cortexa9_0
 PARAMETER console_device = ps7_uart_1
 PARAMETER main_memory = ps7_ddr_0
END


BEGIN PROCESSOR
 PARAMETER DRIVER_NAME = cpu_cortexa9
 PARAMETER HW_INSTANCE = ps7_cortexa9_0
END


BEGIN DRIVER
 PARAMETER DRIVER_NAME = generic
 PARAMETER HW_INSTANCE = H_Aux_Module_M_AAIO_0
 PARAMETER clock-names =  S_AXI_ACLK
 PARAMETER clocks = misc_clk_0
 PARAMETER compatible = xlnx,M-AAIO-1.0
 PARAMETER reg = 0x43c60000 0x1000
 PARAMETER xlnx,s-axi-reg-num = 4
END

BEGIN DRIVER
 PARAMETER DRIVER_NAME = generic
 PARAMETER HW_INSTANCE = H_HA_SCIM_H_Arbiter_M_Arbiter_Error_Intc
 PARAMETER clock-names =  S_AXI_ACLK
 PARAMETER clocks = misc_clk_0
 PARAMETER compatible = xlnx,M-Arbiter-Error-Intc-1.0
 PARAMETER reg = 0x43c03000 0x1000
 PARAMETER xlnx,s-axi-reg-num = 7
END

BEGIN DRIVER
 PARAMETER DRIVER_NAME = generic
 PARAMETER HW_INSTANCE = H_HA_SCIM_H_HA_Sch_M_HA_Sch_Top
 PARAMETER clock-names =  S_AXI_ACLK
 PARAMETER clocks = misc_clk_0
 PARAMETER compatible = xlnx,M-HA-Sch-Top-1.0
 PARAMETER reg = 0x43c02000 0x1000
 PARAMETER xlnx,s-axi-reg-num = 32
END

BEGIN DRIVER
 PARAMETER DRIVER_NAME = generic
 PARAMETER HW_INSTANCE = H_HA_SCIM_H_SCIM_CAT_LMAC_M_CAT_Tx_SCIM_LMAC
 PARAMETER clock-names =  S_AXI_ACLK
 PARAMETER clocks = misc_clk_0
 PARAMETER compatible = xlnx,m-tx-error-intc-1.0
 PARAMETER reg = 0x43c05000 0x1000
 PARAMETER xlnx,s-axi-reg-num = 4
END

BEGIN DRIVER
 PARAMETER DRIVER_NAME = generic
 PARAMETER HW_INSTANCE = H_HA_SCIM_H_SCIM_COM_PHY_M_SCI_COM_PHY
 PARAMETER clock-names =  S_AXI_ACLK
 PARAMETER clocks = misc_clk_0
 PARAMETER compatible = xlnx,M-SCIM-S-AXI-CFG-1.0
 PARAMETER reg = 0x43c01000 0x1000
 PARAMETER xlnx,s-axi-reg-num = 32
END

BEGIN DRIVER
 PARAMETER DRIVER_NAME = generic
 PARAMETER HW_INSTANCE = H_HA_SCIM_H_SCIM_RAT_LMAC_low_mac
 PARAMETER clock-names =  work_clk s00_axi_aclk
 PARAMETER clocks = misc_clk_0>, <&misc_clk_0
 PARAMETER compatible = xlnx,xpu-1.0
 PARAMETER reg = 0x43c10000 0x10000
 PARAMETER xlnx,s00-axi-addr-width = 8
 PARAMETER xlnx,s00-axi-data-width = 32
END

BEGIN DRIVER
 PARAMETER DRIVER_NAME = generic
 PARAMETER HW_INSTANCE = H_HA_SCIM_H_SCIM_RAT_LMAC_phy_rx_intf
 PARAMETER clock-names =  data_clock s00_axi_aclk
 PARAMETER clocks = misc_clk_0>, <&misc_clk_0
 PARAMETER compatible = xlnx,rx-1.0
 PARAMETER reg = 0x43c20000 0x10000
 PARAMETER xlnx,s00-axi-addr-width = 7
 PARAMETER xlnx,s00-axi-data-width = 32
END

BEGIN DRIVER
 PARAMETER DRIVER_NAME = generic
 PARAMETER HW_INSTANCE = H_HA_SCIM_H_SCIM_RAT_LMAC_phy_tx_intf
 PARAMETER clock-names =  s00_axis_aclk s00_axi_aclk
 PARAMETER clocks = misc_clk_0>, <&misc_clk_0
 PARAMETER compatible = xlnx,tx-1.0
 PARAMETER reg = 0x43c30000 0x10000
 PARAMETER xlnx,s00-axi-addr-width = 7
 PARAMETER xlnx,s00-axi-data-width = 32
END

BEGIN DRIVER
 PARAMETER DRIVER_NAME = generic
 PARAMETER HW_INSTANCE = H_HA_SCIM_M_SCIM_RAT_PHY
 PARAMETER clock-names =  S_AXI_ACLK
 PARAMETER clocks = misc_clk_0
 PARAMETER compatible = xlnx,M-SCIM-S-AXI-CFG-1.0
 PARAMETER reg = 0x43c00000 0x1000
 PARAMETER xlnx,s-axi-reg-num = 32
END

BEGIN DRIVER
 PARAMETER DRIVER_NAME = generic
 PARAMETER HW_INSTANCE = H_Z7_Ctrl_Matrix_H_DMA_AXI_DataFIFO_M_SCIM_DMA_AXIS_FIFO
 PARAMETER clock-names =  S_AXI_ACLK
 PARAMETER clocks = misc_clk_0
 PARAMETER compatible = xlnx,M-SCIM-DMA-AXIS-FIFO-1.0
 PARAMETER reg = 0x43c06000 0x1000
 PARAMETER xlnx,s-axi-reg-num = 32
END

BEGIN DRIVER
 PARAMETER DRIVER_NAME = generic
 PARAMETER HW_INSTANCE = H_Z7_Ctrl_Matrix_H_DMA_Data_Ctr_Rx_M_Rx_SCIM_LMAC
 PARAMETER clock-names =  S_AXI_ACLK
 PARAMETER clocks = misc_clk_0
 PARAMETER compatible = xlnx,M-SCIM-HA-rx-1.0
 PARAMETER reg = 0x43c04000 0x1000
 PARAMETER xlnx,s-axi-reg-num = 6
END

BEGIN DRIVER
 PARAMETER DRIVER_NAME = axi_dma
 PARAMETER HW_INSTANCE = H_Z7_Ctrl_Matrix_IP_AXIDMA_CAT_Tx_DMA
 PARAMETER clock-names =  s_axi_lite_aclk m_axi_sg_aclk m_axi_mm2s_aclk m_axi_s2mm_aclk
 PARAMETER clocks = misc_clk_0>, <&misc_clk_0>, <&misc_clk_0>, <&clkc 15
 PARAMETER compatible = xlnx,axi-dma-7.1 xlnx,axi-dma-1.00.a
 PARAMETER interrupt-names =  mm2s_introut
 PARAMETER interrupt-parent = intc
 PARAMETER interrupts = 0 31 4
 PARAMETER reg = 0x4ffe0000 0x10000
 PARAMETER xlnx,addrwidth = 32
 PARAMETER xlnx,sg-length-width = 14
END

BEGIN DRIVER
 PARAMETER DRIVER_NAME = axi_dma
 PARAMETER HW_INSTANCE = H_Z7_Ctrl_Matrix_IP_AXIDMA_RAT_Tx_DMA
 PARAMETER clock-names =  s_axi_lite_aclk m_axi_sg_aclk m_axi_mm2s_aclk m_axi_s2mm_aclk
 PARAMETER clocks = misc_clk_0>, <&misc_clk_0>, <&misc_clk_0>, <&clkc 15
 PARAMETER compatible = xlnx,axi-dma-7.1 xlnx,axi-dma-1.00.a
 PARAMETER interrupt-names =  mm2s_introut
 PARAMETER interrupt-parent = intc
 PARAMETER interrupts = 0 29 4
 PARAMETER reg = 0x50000000 0x10000
 PARAMETER xlnx,addrwidth = 32
 PARAMETER xlnx,sg-length-width = 14
END

BEGIN DRIVER
 PARAMETER DRIVER_NAME = axi_dma
 PARAMETER HW_INSTANCE = H_Z7_Ctrl_Matrix_IP_AXIDMA_Rx_DMA
 PARAMETER clock-names =  s_axi_lite_aclk m_axi_sg_aclk m_axi_mm2s_aclk m_axi_s2mm_aclk
 PARAMETER clocks = misc_clk_0>, <&misc_clk_0>, <&clkc 15>, <&misc_clk_0
 PARAMETER compatible = xlnx,axi-dma-7.1 xlnx,axi-dma-1.00.a
 PARAMETER interrupt-names =  s2mm_introut
 PARAMETER interrupt-parent = intc
 PARAMETER interrupts = 0 30 4
 PARAMETER reg = 0x4fff0000 0x10000
 PARAMETER xlnx,addrwidth = 32
 PARAMETER xlnx,sg-length-width = 14
END

BEGIN DRIVER
 PARAMETER DRIVER_NAME = generic
 PARAMETER HW_INSTANCE = H_Z7_Ctrl_Matrix_testMailbox_0
 PARAMETER clock-names =  s00_axi_aclk
 PARAMETER clocks = misc_clk_0
 PARAMETER compatible = xlnx,testMailbox-1.0
 PARAMETER reg = 0x43c40000 0x10000
 PARAMETER xlnx,s00-axi-addr-width = 5
 PARAMETER xlnx,s00-axi-data-width = 32
END

BEGIN DRIVER
 PARAMETER DRIVER_NAME = generic
 PARAMETER HW_INSTANCE = ps7_afi_0
END

BEGIN DRIVER
 PARAMETER DRIVER_NAME = generic
 PARAMETER HW_INSTANCE = ps7_afi_1
END

BEGIN DRIVER
 PARAMETER DRIVER_NAME = generic
 PARAMETER HW_INSTANCE = ps7_afi_2
END

BEGIN DRIVER
 PARAMETER DRIVER_NAME = generic
 PARAMETER HW_INSTANCE = ps7_afi_3
END

BEGIN DRIVER
 PARAMETER DRIVER_NAME = generic
 PARAMETER HW_INSTANCE = ps7_coresight_comp_0
END

BEGIN DRIVER
 PARAMETER DRIVER_NAME = ddrps
 PARAMETER HW_INSTANCE = ps7_ddr_0
 PARAMETER reg = 0x0 0x40000000
END

BEGIN DRIVER
 PARAMETER DRIVER_NAME = ddrcps
 PARAMETER HW_INSTANCE = ps7_ddrc_0
END

BEGIN DRIVER
 PARAMETER DRIVER_NAME = devcfg
 PARAMETER HW_INSTANCE = ps7_dev_cfg_0
END

BEGIN DRIVER
 PARAMETER DRIVER_NAME = none
 PARAMETER HW_INSTANCE = ps7_dma_ns
END

BEGIN DRIVER
 PARAMETER DRIVER_NAME = dmaps
 PARAMETER HW_INSTANCE = ps7_dma_s
END

BEGIN DRIVER
 PARAMETER DRIVER_NAME = emacps
 PARAMETER HW_INSTANCE = ps7_ethernet_0
 PARAMETER enet-reset = gpio0 8 0
 PARAMETER phy-mode = rgmii-id
 PARAMETER xlnx,ptp-enet-clock = 111111115
END

BEGIN DRIVER
 PARAMETER DRIVER_NAME = emacps
 PARAMETER HW_INSTANCE = ps7_ethernet_1
 PARAMETER enet-reset = gpio0 51 0
 PARAMETER local-mac-address = 00 0a 35 00 00 01
 PARAMETER xlnx,ptp-enet-clock = 111111115
END

BEGIN DRIVER
 PARAMETER DRIVER_NAME = globaltimerps
 PARAMETER HW_INSTANCE = ps7_globaltimer_0
END

BEGIN DRIVER
 PARAMETER DRIVER_NAME = gpiops
 PARAMETER HW_INSTANCE = ps7_gpio_0
 PARAMETER emio-gpio-width = 64
 PARAMETER gpio-mask-high = 0
 PARAMETER gpio-mask-low = 22016
END

BEGIN DRIVER
 PARAMETER DRIVER_NAME = generic
 PARAMETER HW_INSTANCE = ps7_gpv_0
END

BEGIN DRIVER
 PARAMETER DRIVER_NAME = generic
 PARAMETER HW_INSTANCE = ps7_intc_dist_0
END

BEGIN DRIVER
 PARAMETER DRIVER_NAME = generic
 PARAMETER HW_INSTANCE = ps7_iop_bus_config_0
END

BEGIN DRIVER
 PARAMETER DRIVER_NAME = generic
 PARAMETER HW_INSTANCE = ps7_l2cachec_0
END

BEGIN DRIVER
 PARAMETER DRIVER_NAME = ocmcps
 PARAMETER HW_INSTANCE = ps7_ocmc_0
END

BEGIN DRIVER
 PARAMETER DRIVER_NAME = pl310ps
 PARAMETER HW_INSTANCE = ps7_pl310_0
END

BEGIN DRIVER
 PARAMETER DRIVER_NAME = pmups
 PARAMETER HW_INSTANCE = ps7_pmu_0
END

BEGIN DRIVER
 PARAMETER DRIVER_NAME = qspips
 PARAMETER HW_INSTANCE = ps7_qspi_0
 PARAMETER is-dual = 0
 PARAMETER spi-rx-bus-width = 4
 PARAMETER spi-tx-bus-width = 4
END

BEGIN DRIVER
 PARAMETER DRIVER_NAME = generic
 PARAMETER HW_INSTANCE = ps7_qspi_linear_0
END

BEGIN DRIVER
 PARAMETER DRIVER_NAME = ramps
 PARAMETER HW_INSTANCE = ps7_ram_0
END

BEGIN DRIVER
 PARAMETER DRIVER_NAME = none
 PARAMETER HW_INSTANCE = ps7_ram_1
END

BEGIN DRIVER
 PARAMETER DRIVER_NAME = generic
 PARAMETER HW_INSTANCE = ps7_scuc_0
END

BEGIN DRIVER
 PARAMETER DRIVER_NAME = scugic
 PARAMETER HW_INSTANCE = ps7_scugic_0
END

BEGIN DRIVER
 PARAMETER DRIVER_NAME = scutimer
 PARAMETER HW_INSTANCE = ps7_scutimer_0
END

BEGIN DRIVER
 PARAMETER DRIVER_NAME = scuwdt
 PARAMETER HW_INSTANCE = ps7_scuwdt_0
END

BEGIN DRIVER
 PARAMETER DRIVER_NAME = generic
 PARAMETER HW_INSTANCE = ps7_sd_0
 PARAMETER xlnx,has-cd = 1
 PARAMETER xlnx,has-power = 0
 PARAMETER xlnx,has-wp = 0
END

BEGIN DRIVER
 PARAMETER DRIVER_NAME = slcrps
 PARAMETER HW_INSTANCE = ps7_slcr_0
END

BEGIN DRIVER
 PARAMETER DRIVER_NAME = uartps
 PARAMETER HW_INSTANCE = ps7_uart_1
END

BEGIN DRIVER
 PARAMETER DRIVER_NAME = xadcps
 PARAMETER HW_INSTANCE = ps7_xadc_0
END


