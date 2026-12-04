#include "ring_buf.h"
#include <string.h>

/* Bariera kompilatora + pamięci (jednordzeniowy Cortex-M4: wystarcza, by zapis danych
 * poprzedzał publikację indeksu). */
#define RB_BARRIER() __atomic_thread_fence(__ATOMIC_SEQ_CST)

void ring_buf_init(ring_buf_t *rb)
{
    rb->head = 0;
    rb->tail = 0;
    rb->dropped = 0;
}

bool ring_buf_push(ring_buf_t *rb, const can_frame_t *f)
{
    const uint32_t head = rb->head;
    if ((uint32_t)(head - rb->tail) >= RING_BUF_SIZE) {
        rb->dropped++;
        return false;
    }
    can_frame_t *s = &rb->slot[head & (RING_BUF_SIZE - 1u)];
    s->id = f->id;
    s->len = f->len > RING_FRAME_MAX ? (uint8_t)RING_FRAME_MAX : f->len;
    memcpy(s->data, f->data, s->len);
    RB_BARRIER();
    rb->head = head + 1u;
    return true;
}

bool ring_buf_pop(ring_buf_t *rb, can_frame_t *out)
{
    const uint32_t tail = rb->tail;
    if (tail == rb->head) {
        return false;
    }
    RB_BARRIER();
    *out = rb->slot[tail & (RING_BUF_SIZE - 1u)];
    RB_BARRIER();
    rb->tail = tail + 1u;
    return true;
}
