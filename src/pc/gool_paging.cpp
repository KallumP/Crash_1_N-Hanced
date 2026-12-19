#include "pc/gool_paging.h"
#include "ns.h"

static void Push(gool_object *obj, uint32_t value) {
  *(obj->sp++) = value;
}

void GoolPagingOp(gool_object *obj, int sop, uint32_t *arg) {
  int res, count;

  switch (sop) {
  case 1:
    obj->misc_entry = NSOpen(arg, 0, 1);
    break;
  case 2:
    obj->misc_flag = NSClose(arg, 1);
    break;
  case 3:
    res = NSClose(arg, 0);
    Push(obj, res);
    break;
  case 4:
    res = NSCountAvailablePages();
    Push(obj, res);
    break;
  case 5:
    count = *arg;
    res = NSCountAvailablePages2(&obj->sp[-count], count);
    obj->sp -= count;
    Push(obj, res);
    break;
  case 6:
    obj->misc_entry = NSOpen(arg, 1, 1);
    break;
  }
}
