/** ring_buf.h — kolejka SPSC ramek CAN: producent = przerwanie FDCAN, konsument = pętla główna. */
#ifndef RING_BUF_H
#define RING_BUF_H

#include <stdbool.h>
#include <stdint.h>

#define RING_BUF_SIZE     16U   /* potęga 2 */
#define RING_FRAME_MAX    64U

typedef struct {
    uint32_t id;
    uint8_t  len;
    uint8_t  data[RING_FRAME_MAX];
} can_frame_t;

typedef struct {
    can_frame_t       slot[RING_BUF_SIZE];
    volatile uint32_t head;     /* zapisuje tylko producent */
    volatile uint32_t tail;     /* zapisuje tylko konsument */
    volatile uint32_t dropped;
} ring_buf_t;

void ring_buf_init(ring_buf_t *rb);
bool ring_buf_push(ring_buf_t *rb, const can_frame_t *f);   /* false = pełna, ramka odrzucona */
bool ring_buf_pop(ring_buf_t *rb, can_frame_t *out);        /* false = pusta */

#endif
