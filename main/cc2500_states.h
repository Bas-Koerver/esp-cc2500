#ifndef CC2500_STATES_H
#define CC2500_STATES_H

typedef enum {
    CC2500_STATUS_STATE_IDLE             = 0x00,
    CC2500_STATUS_STATE_RX               = 0x01,
    CC2500_STATUS_STATE_TX               = 0x02,
    CC2500_STATUS_STATE_FSTXON           = 0x03,
    CC2500_STATUS_STATE_CALIBRATE        = 0x04,
    CC2500_STATUS_STATE_SETTLING         = 0x05,
    CC2500_STATUS_STATE_RXFIFO_OVERFLOW  = 0x06,
    CC2500_STATUS_STATE_TXFIFO_UNDERFLOW = 0x07,
} cc2500_status_state_t;

typedef enum {                                      // CC2500 doc State figure 15, page 39
    CC2500_MARC_STATE_SLEEP               = 0x00,
    CC2500_MARC_STATE_IDLE                = 0x01,
    CC2500_MARC_STATE_XOFF                = 0x02,
    CC2500_MARC_STATE_VCOON_MC            = 0x03,   // MANCAL
    CC2500_MARC_STATE_REGON_MC            = 0x04,   // MANCAL
    CC2500_MARC_STATE_MANCAL              = 0x05,
    CC2500_MARC_STATE_VCOON               = 0x06,   // FS_WAKEUP
    CC2500_MARC_STATE_REGON               = 0x07,   // FS_WAKEUP
    CC2500_MARC_STATE_STARTCAL            = 0x08,   // CALIBRATE
    CC2500_MARC_STATE_BWBOOST             = 0x09,   // SETTLING
    CC2500_MARC_STATE_FS_LOCK             = 0x0A,   // SETTLING
    CC2500_MARC_STATE_IFADCON             = 0x0B,   // SETTLING
    CC2500_MARC_STATE_ENDCAL              = 0x0C,   // CALIBRATE
    CC2500_MARC_STATE_RX                  = 0x0D,
    CC2500_MARC_STATE_RX_END              = 0x0E,   // RX
    CC2500_MARC_STATE_RX_RST              = 0x0F,   // RX
    CC2500_MARC_STATE_TXRX_SWITCH         = 0x10,   // TXRX_SETTLING
    CC2500_MARC_STATE_RXFIFO_OVERFLOW     = 0x11,
    CC2500_MARC_STATE_FSTXON              = 0x12,
    CC2500_MARC_STATE_TX                  = 0x13,
    CC2500_MARC_STATE_TX_END              = 0x14,   // TX
    CC2500_MARC_STATE_RXTX_SWITCH         = 0x15,   // RXTX_SETTLING
    CC2500_MARC_STATE_TXFIFO_UNDERFLOW    = 0x16,
} cc2500_marc_state_t;

#endif //CC2500_STATES_H
