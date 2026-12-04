#include "test.h"
#include "ring_buf.h"

static ring_buf_t rb;

void test_ring_buf(void)
{
    can_frame_t f = {0}, o;
    ring_buf_init(&rb);
    CHECK(!ring_buf_pop(&rb, &o));
    for (uint32_t i = 0; i < RING_BUF_SIZE; ++i) {
        f.id = 0x100 + i; f.len = 8; f.data[0] = (uint8_t)i;
        CHECK(ring_buf_push(&rb, &f));
    }
    CHECK(!ring_buf_push(&rb, &f));             /* pełna */
    CHECK_EQ_INT(rb.dropped, 1);
    for (uint32_t i = 0; i < RING_BUF_SIZE; ++i) {
        CHECK(ring_buf_pop(&rb, &o));
        CHECK_EQ_INT(o.id, 0x100 + i);
        CHECK_EQ_INT(o.data[0], i);
    }
    CHECK(!ring_buf_pop(&rb, &o));
    /* Zawijanie indeksów */
    for (uint32_t i = 0; i < 3 * RING_BUF_SIZE; ++i) {
        f.id = i; CHECK(ring_buf_push(&rb, &f));
        CHECK(ring_buf_pop(&rb, &o)); CHECK_EQ_INT(o.id, i);
    }
    /* Długość obcinana do RING_FRAME_MAX */
    f.len = 200; CHECK(ring_buf_push(&rb, &f));
    CHECK(ring_buf_pop(&rb, &o)); CHECK_EQ_INT(o.len, RING_FRAME_MAX);
}
