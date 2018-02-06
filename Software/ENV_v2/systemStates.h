
#ifndef SYSTEMSTATES_H
#define SYSTEMSTATE_H

enum State{
  STATE_START = 0,
  CLOUD_CONNECTED,
  LOCAL_LOG,
  SYNC,
  NUM_STATES
};

enum system_modes {
  RUNNING = 0,
  TO_RESET,
  TO_DFU,
  TO_SAFEMODE,
};

extern State system_state;
extern system_modes pMode;
#endif
