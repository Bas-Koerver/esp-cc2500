#ifndef CC2500_REG_H
#define CC2500_REG_H

// CC2500 configuration registers
#define CC2500_REG_IOCFG2               0x00U
#define CC2500_REG_IOCFG1               0x01U
#define CC2500_REG_IOCFG0               0x02U
#define CC2500_REG_FIFOTHR              0x03U
#define CC2500_REG_SYNC1                0x04U
#define CC2500_REG_SYNC0                0x05U
#define CC2500_REG_PKTLEN               0x06U
#define CC2500_REG_PKTCTRL1             0x07U
#define CC2500_REG_PKTCTRL0             0x08U
#define CC2500_REG_ADDR                 0x09U
#define CC2500_REG_CHANNR               0x0AU
#define CC2500_REG_FSCTRL1              0x0BU
#define CC2500_REG_FSCTRL0              0x0CU
#define CC2500_REG_FREQ2                0x0DU
#define CC2500_REG_FREQ1                0x0EU
#define CC2500_REG_FREQ0                0x0FU
#define CC2500_REG_MDMCFG4              0x10U
#define CC2500_REG_MDMCFG3              0x11U
#define CC2500_REG_MDMCFG2              0x12U
#define CC2500_REG_MDMCFG1              0x13U
#define CC2500_REG_MDMCFG0              0x14U
#define CC2500_REG_DEVIATN              0x15U
#define CC2500_REG_MCSM2                0x16U
#define CC2500_REG_MCSM1                0x17U
#define CC2500_REG_MCSM0                0x18U
#define CC2500_REG_FOCCFG               0x19U
#define CC2500_REG_BSCFG                0x1AU
#define CC2500_REG_AGCCTRL2             0x1BU
#define CC2500_REG_AGCCTRL1             0x1CU
#define CC2500_REG_AGCCTRL0             0x1DU
#define CC2500_REG_WOREVT1              0x1EU
#define CC2500_REG_WOREVT0              0x1FU
#define CC2500_REG_WORCTRL              0x20U
#define CC2500_REG_FREND1               0x21U
#define CC2500_REG_FREND0               0x22U
#define CC2500_REG_FSCAL3               0x23U
#define CC2500_REG_FSCAL2               0x24U
#define CC2500_REG_FSCAL1               0x25U
#define CC2500_REG_FSCAL0               0x26U
#define CC2500_REG_RCCTRL1              0x27U
#define CC2500_REG_RCCTRL0              0x28U
#define CC2500_REG_FSTEST               0x29U
#define CC2500_REG_PTEST                0x2AU
#define CC2500_REG_AGCTEST              0x2BU
#define CC2500_REG_TEST2                0x2CU
#define CC2500_REG_TEST1                0x2DU
#define CC2500_REG_TEST0                0x2EU
// 0x2F reserved.

// CC2500 status registers
#define CC2500_STATUS_PARTNUM           0x30U
#define CC2500_STATUS_VERSION           0x31U
#define CC2500_STATUS_FREQEST           0x32U
#define CC2500_STATUS_LQI               0x33U
#define CC2500_STATUS_RSSI              0x34U
#define CC2500_STATUS_MARCSTATE         0x35U
#define CC2500_STATUS_WORTIME1          0x36U
#define CC2500_STATUS_WORTIME0          0x37U
#define CC2500_STATUS_PKTSTATUS         0x38U
#define CC2500_STATUS_VCO_VC_DAC        0x39U
#define CC2500_STATUS_TXBYTES           0x3AU
#define CC2500_STATUS_RXBYTES           0x3BU
#define CC2500_STATUS_RCCTRL1_STATUS    0x3CU
#define CC2500_STATUS_RCCTRL0_STATUS    0x3DU

#define CC2500_PATABLE_ADDR             0x3EU
#define CC2500_FIFO_ADDR                0x3FU

#endif // CC2500_REG_H
