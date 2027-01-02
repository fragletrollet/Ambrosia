// The new JUNK and RECORD of the worn effects, see core/worn/wreck.h and record.h.
#include "core/worn/wreck.h"
namespace xxl {
namespace worn {
void Init(Wreck* w) { w->Init(); }
void Init(Rough* w) { w->Init(); }
void Set(Wreck* w, const Wreck::Knobs& k) { w->Set(k); }
void Set(Rough* w, const Rough::Knobs& k) { w->Set(k); }
void Process(Wreck* w, float* l, float* r, int size) { w->Process(l, r, size); }
void Process(Rough* w, float* l, float* r, int size) { w->Process(l, r, size); }
}  // namespace worn
}  // namespace xxl
