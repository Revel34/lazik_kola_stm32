#include "drv_can.h"
#include <string.h>
#include "app_config.h"
#include "can_proto.h"
#include "fdcan.h"

static ring_buf_t       *s_rx;
static volatile uint32_t s_busoff_pending;
static uint32_t          s_busoff_count;
static uint32_t          s_busoff_consecutive;
static uint32_t          s_tx_dropped;

bool drv_can_init(ring_buf_t *rx)
{
    s_rx = rx;

#if CAN_DATA_RATE_KBPS == 2000
    /* 1M / 2M z BRS: faza danych 80 MHz / 1 / 40 TQ = 2 Mbit/s, SP 80%, TDC wymagane. */
    hfdcan2.Init.DataPrescaler = 1;
    if (HAL_FDCAN_Init(&hfdcan2) != HAL_OK) {
        return false;
    }
    if (HAL_FDCAN_ConfigTxDelayCompensation(&hfdcan2, 32U, 0U) != HAL_OK ||
        HAL_FDCAN_EnableTxDelayCompensation(&hfdcan2) != HAL_OK) {
        return false;
    }
#elif CAN_DATA_RATE_KBPS != 1000
#error "CAN_DATA_RATE_KBPS: obsługiwane 1000 (1M/1M) lub 2000 (1M/2M BRS)"
#endif

    /* Akceptuj tylko komendę 0x100 i poll kół 0x101..0x104 (ramki PDS 0x064 itp. odrzuca sprzęt). */
    FDCAN_FilterTypeDef f = {0};
    f.IdType = FDCAN_STANDARD_ID;
    f.FilterIndex = 0;
    f.FilterType = FDCAN_FILTER_RANGE;
    f.FilterConfig = FDCAN_FILTER_TO_RXFIFO0;
    f.FilterID1 = CAN_ID_DRIVE_CMD;
    f.FilterID2 = CAN_ID_FB_BASE + NUM_WHEELS;
    if (HAL_FDCAN_ConfigFilter(&hfdcan2, &f) != HAL_OK) {
        return false;
    }
    if (HAL_FDCAN_ConfigGlobalFilter(&hfdcan2, FDCAN_REJECT, FDCAN_REJECT,
                                     FDCAN_REJECT_REMOTE, FDCAN_REJECT_REMOTE) != HAL_OK) {
        return false;
    }
    if (HAL_FDCAN_ActivateNotification(&hfdcan2, FDCAN_IT_RX_FIFO0_NEW_MESSAGE | FDCAN_IT_BUS_OFF, 0U) != HAL_OK) {
        return false;
    }
    return HAL_FDCAN_Start(&hfdcan2) == HAL_OK;
}

bool drv_can_send(uint32_t id, const uint8_t *data, uint8_t len)
{
    if (HAL_FDCAN_GetTxFifoFreeLevel(&hfdcan2) == 0U) {
        s_tx_dropped++;
        return false;
    }
    const uint8_t dlc = can_len_to_dlc(len);
    uint8_t buf[64] = {0};
    memcpy(buf, data, len);

    FDCAN_TxHeaderTypeDef h = {0};
    h.Identifier = id;
    h.IdType = FDCAN_STANDARD_ID;
    h.TxFrameType = FDCAN_DATA_FRAME;
    h.DataLength = dlc;                 /* w HAL G4: FDCAN_DLC_BYTES_x == kod DLC 0..15 */
    h.ErrorStateIndicator = FDCAN_ESI_ACTIVE;
#if CAN_DATA_RATE_KBPS == 2000
    h.BitRateSwitch = FDCAN_BRS_ON;
#else
    h.BitRateSwitch = FDCAN_BRS_OFF;    /* 1M/1M: bez przełączania prędkości */
#endif
    h.FDFormat = FDCAN_FD_CAN;
    h.TxEventFifoControl = FDCAN_NO_TX_EVENTS;
    h.MessageMarker = 0;
    if (HAL_FDCAN_AddMessageToTxFifoQ(&hfdcan2, &h, buf) != HAL_OK) {
        s_tx_dropped++;
        return false;
    }
    return true;
}

bool drv_can_service(void)
{
    if (s_busoff_pending == 0U) {
        return false;
    }
    s_busoff_pending = 0U;
    s_busoff_count++;
    s_busoff_consecutive++;
    /* Po bus-off sprzęt ustawia CCCR.INIT. Skasowanie INIT uruchamia standardową sekwencję
     * powrotu (128 x 11 bitów recesywnych), potem węzeł znów nadaje. */
    CLEAR_BIT(hfdcan2.Instance->CCCR, FDCAN_CCCR_INIT);
    return true;
}

void drv_can_note_rx_ok(void)
{
    s_busoff_consecutive = 0U;
}

bool drv_can_is_healthy(void)
{
    return s_busoff_consecutive < CAN_BUSOFF_MAX_RESTARTS;
}

uint32_t drv_can_busoff_count(void) { return s_busoff_count; }
uint32_t drv_can_tx_dropped(void)   { return s_tx_dropped; }

/* ── Przerwania (FDCAN2_IT0) — tylko kopiowanie, bez obliczeń ──────────────── */
void HAL_FDCAN_RxFifo0Callback(FDCAN_HandleTypeDef *hfdcan, uint32_t RxFifo0ITs)
{
    if (hfdcan->Instance != FDCAN2 || (RxFifo0ITs & FDCAN_IT_RX_FIFO0_NEW_MESSAGE) == 0U) {
        return;
    }
    FDCAN_RxHeaderTypeDef h;
    can_frame_t f;
    while (HAL_FDCAN_GetRxFifoFillLevel(hfdcan, FDCAN_RX_FIFO0) > 0U) {
        if (HAL_FDCAN_GetRxMessage(hfdcan, FDCAN_RX_FIFO0, &h, f.data) != HAL_OK) {
            break;
        }
        if (h.IdType != FDCAN_STANDARD_ID || h.RxFrameType != FDCAN_DATA_FRAME) {
            continue;
        }
        f.id = h.Identifier;
        f.len = can_dlc_to_len((uint8_t)(h.DataLength & 0x0FU));
        if (s_rx != 0) {
            (void)ring_buf_push(s_rx, &f);
        }
    }
}

void HAL_FDCAN_ErrorStatusCallback(FDCAN_HandleTypeDef *hfdcan, uint32_t ErrorStatusITs)
{
    if (hfdcan->Instance == FDCAN2 && (ErrorStatusITs & FDCAN_IT_BUS_OFF) != 0U &&
        (hfdcan->Instance->PSR & FDCAN_PSR_BO) != 0U) {
        s_busoff_pending = 1U;
    }
}
