#include "pc/gool_paging.h"
#include "ns.h"

void GoolPagingOp(gool_object *obj, int sop, uint32_t *arg) {
  int res, count;

  switch (sop) {
  case GOOL_PAGING_OPEN:
    obj->misc_entry = NSOpen(arg, 0, 1);
    break;
  case GOOL_PAGING_CLOSE:
    obj->misc_flag = NSClose(arg, 1);
    break;
  case GOOL_PAGING_IS_LOADED:
    res = NSClose(arg, 0);
    GoolObjectPush(obj, res);
    break;
  case GOOL_PAGING_FREE_PAGES:
    res = NSCountAvailablePages();
    GoolObjectPush(obj, res);
    break;
  case GOOL_PAGING_PAGES_TO_LOAD:
    count = *arg;
    res = NSCountAvailablePages2(&obj->sp[-count], count);
    obj->sp -= count;
    GoolObjectPush(obj, res);
    break;
  case GOOL_PAGING_OPEN_PHYSICAL:
    obj->misc_entry = NSOpen(arg, 1, 1);
    break;
  }
}
