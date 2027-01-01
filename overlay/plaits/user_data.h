// Replacement for Plaits' user_data.h: this program has no user data in flash.
#ifndef PLAITS_USER_DATA_H_
#define PLAITS_USER_DATA_H_
#include "stmlib/stmlib.h"
namespace plaits {
class UserData {
 public:
  enum { ADDRESS = 0, SIZE = 0x1000 };
  inline const uint8_t* ptr(int slot) const { return NULL; }
  inline bool Save(uint8_t* rx_buffer, int slot) { return false; }
};
}  // namespace plaits
#endif
