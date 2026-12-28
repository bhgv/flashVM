/* Copyright (c) 2026 bhgv
 * EN: Explicit two-stream native multiplexing over one granted reliable carrier.
 * RU: Явное native мультиплексирование двух потоков поверх одного надёжного носителя.
 */
#ifndef PHY_BIDIR_H
#define PHY_BIDIR_H
#include "phy.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef struct PhyBidir PhyBidir; /* Owned native pump, never a VFS authority. */

#define PHY_BIDIR_LANES 2U /* Number of lanes in the original profile. */
#define PHY_BIDIR_MAX_LANES 3U /* Original lanes plus one negotiated service lane. */
#define PHY_BIDIR_MAX_CAPACITY (1024U * 1024U) /* P9MX v1 credit limit per lane. */


/* EN: Consume connected reliable ordered stream on every outcome; owned mux/NULL.
 * Capacity from 1024 to PHY_BIDIR_MAX_CAPACITY bounds each direction of each lane. Starts one native
 * I/O owner. This separate constructor explicitly opts into two logical streams.
 * Ordinary Styx client/server constructors never call it or upgrade a live stream.
 * Both peers must explicitly choose P9MX v1; no probing/fallback/auth.
 * RU: Поглотить carrier всегда; свой mux/NULL. capacity ограничивает каждую очередь,
 * один native I/O owner. Только этот отдельный constructor включает два logical streams;
 * обычные Styx constructors не включают его. Оба конца явно выбирают P9MX v1. */
PhyBidir *phybidircreate(RemotePhy *carrier, size_t capacity);


/* EN: Consume carrier like phybidircreate. Reserve lanes between PHY_BIDIR_LANES
 * and PHY_BIDIR_MAX_LANES. Extra lanes grant no credit until taken. Ensure both
 * peers support an extra lane before taking it. NULL on failure.
 * RU: Принять carrier как phybidircreate. Резервировать от PHY_BIDIR_LANES до
 * PHY_BIDIR_MAX_LANES потоков. Дополнительный поток выдаёт кредит только при взятии.
 * Перед взятием согласовать поддержку на обеих сторонах. NULL при отказе. */
PhyBidir *phybidircreate_lanes(RemotePhy *carrier, size_t capacity, unsigned lanes);


/* EN: Owner-only take a configured lane once; owned RemotePhy/NULL, no extra wire open.
 * Match channel IDs at both peers: e.g.0 A-client/B-server,1 B-client/A-server.
 * Each returned stream has its own I/O owner and thread-safe sticky wake.
 * RU: Владелец получает настроенный поток один раз; свой RemotePhy/NULL. ID согласованы с peer;
 * у каждого потока свой I/O owner и thread-safe sticky wake. */
RemotePhy *phybidirchannel(PhyBidir *mux, unsigned channel);

/* EN: Block until the channel generation changes. Does not consume bytes or its
 * sticky wake. Start with generation zero and retain mux until the observer joins.
 * RU: Ждать смены поколения канала, не снимая данные и сигнал. Начать с нуля,
 * удерживать mux до завершения ожидающего потока. */
int phybidirwaitchange(PhyBidir *mux, unsigned channel, unsigned *generation);


/* EN: Owner stops/joins native pump and consumes mux; NULL harmless. Never call on
 * pump thread. Other channel owners may still retire concurrently: their handles
 * and wake pins stay valid, reads drain confirmed data then fail. Final channel
 * destruction releases carrier storage. No automatic reconnect or replay.
 * RU: Owner останавливает/join pump и поглощает mux. Каналы/wake pins живут до
 * своего release; confirmed input дочитывается, затем failure; без reconnect/replay. */
void phybidirfree(PhyBidir *mux);
#ifdef __cplusplus
}
#endif
#endif
