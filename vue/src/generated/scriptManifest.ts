// AUTO-GENERATED from vuesp.config.yaml — do not edit by hand.
// Run: node scripts/generators/script-manifest.mjs

export const SCRIPT_EVENTS = [
  { id: 1, name: 'btn', params: 2, args: ['gpio', 'value'], description: 'button edge', dynamicArgs: false },
  { id: 2, name: 'btn_c', params: 3, args: ['gpio', 'value', 'count'], description: 'button click', dynamicArgs: false },
  { id: 3, name: 'btn_l', params: 2, args: ['gpio', 'value'], description: 'button long press', dynamicArgs: false },
  { id: 4, name: 'btn_r', params: 2, args: ['gpio', 'value'], description: 'button hold repeat', dynamicArgs: false },
  { id: 6, name: 'time', params: 2, args: ['hours', 'minutes'], description: 'uptime clock', dynamicArgs: false },
  { id: 10, name: 'udp', params: 3, args: ['peer', 'type', 'size'], description: 'UDP packet', dynamicArgs: false },
  { id: 30, name: 'remote', params: 0, args: [], description: 'remote event from peer', dynamicArgs: true },
  { id: 32, name: 'zigbee_state', params: 2, args: ['source', 'value'], description: 'Zigbee light on/off state change', dynamicArgs: false },
] as const;

export const SCRIPT_EVENT_ARG_NAMES: Readonly<Record<string, readonly string[]>> = {
  btn: ['gpio', 'value'],
  btn_c: ['gpio', 'value', 'count'],
  btn_l: ['gpio', 'value'],
  btn_r: ['gpio', 'value'],
  time: ['hours', 'minutes'],
  udp: ['peer', 'type', 'size'],
  remote: [],
  zigbee_state: ['source', 'value'],
};

export const SCRIPT_FUNCTIONS = [
  { id: 1, name: 'fade', min: 3, max: 3, ret: 'int', description: 'PWM fade' },
  { id: 2, name: 'udp', min: 2, max: 2, ret: 'int', description: 'send UDP data' },
  { id: 3, name: 'subscribe', min: 2, max: 3, ret: 'int', description: 'subscribe to peer event' },
  { id: 4, name: 'unsubscribe', min: 1, max: 2, ret: 'int', description: 'unsubscribe from peer event' },
  { id: 5, name: 'emit', min: 2, max: 2, ret: 'int', description: 'publish typed event' },
  { id: 8, name: 'getData', min: 1, max: 1, ret: 'any', description: 'read event payload' },
  { id: 14, name: 'ds', min: 1, max: 1, ret: 'float', description: 'Dallas temperature' },
  { id: 15, name: 'dsCount', min: 0, max: 0, ret: 'uint', description: 'Dallas sensor count' },
  { id: 26, name: 'zigbeeOn', min: 0, max: 0, ret: 'int', description: 'turn Zigbee light on' },
  { id: 27, name: 'zigbeeOff', min: 0, max: 0, ret: 'int', description: 'turn Zigbee light off' },
  { id: 28, name: 'zigbeeToggle', min: 0, max: 0, ret: 'int', description: 'toggle Zigbee light' },
  { id: 29, name: 'zigbeeRejoin', min: 0, max: 0, ret: 'int', description: 'start Zigbee network steering' },
  { id: 30, name: 'zigbeeReset', min: 0, max: 0, ret: 'int', description: 'reset Zigbee network and restart' },
  { id: 31, name: 'zigbeeConnected', min: 0, max: 0, ret: 'int', description: 'Zigbee network connection state' },
  { id: 32, name: 'zigbeeLevel', min: 1, max: 1, ret: 'int', description: 'set Zigbee light brightness (0-254)' },
  { id: 33, name: 'zigbeeColor', min: 3, max: 3, ret: 'int', description: 'set Zigbee light RGB color (0-255)' },
  { id: 34, name: 'zigbeeAdc', min: 0, max: 0, ret: 'int', description: 'read ADC GPIO0 raw value (0-4095)' },
] as const;

export const SCRIPT_LIMITS = {
  maxSavedScripts: 15,
  cacheSlots: 6,
  maxScripts: 15,
  maxContexts: 15,
  maxCodeBytes: 512,
  stackSize: 64,
  scratchBytes: 256,
  maxStringLen: 32,
  maxArrayLen: 64,
  maxEventParams: 4,
  instrPerTick: 32,
  usPerTick: 300,
  updateBudgetUs: 3000,
  vars: { u: 10, i: 10, f: 5, s: 2, a: 5, p: 40, e: 4, c: 4 },
} as const;
