#include "made_model.h"

void MadeModelGiveTo(svtx_frame *frame, made_model *model, tgeo_header *header, tgeo_polygon *polygons) {
  entry *model_entry;

  model_entry = reinterpret_cast<entry*>(model->entry_words);
  model_entry->item_count = MADE_MODEL_ITEMS;
  model_entry->items[0] = reinterpret_cast<uint8_t*>(header);
  model_entry->items[1] = reinterpret_cast<uint8_t*>(polygons);
  model->pte.entry_ptr = model_entry;
  frame->tgeo = reinterpret_cast<eid_t>(&model->pte); /* the game tells a pointer from a name by its lowest bit */
}
