// AUTO-GENERATED from vuesp.config.yaml — do not edit by hand.
// Run: node scripts/generators/config.mjs

export const VUESP_CONFIG = {
  "version": 1,
  "project": {
    "name": "vuesp.",
    "board": "esp32-c6",
    "buildProfile": "standard",
    "firmwareVersion": "7.3.0",
    "deviceName": "vuesp.device"
  },
  "features": {
    "dashboard": true,
    "discovery": true,
    "ethernet": false,
    "i2c": false,
    "modbus": false,
    "script": true,
    "serial": false,
    "storage": true,
    "usb": false,
    "zigbee": true
  },
  "network": {
    "wifi": {
      "dhcp": true,
      "ip": [
        192,
        168,
        1,
        12
      ],
      "subnet": [
        255,
        255,
        255,
        0
      ],
      "gateway": [
        192,
        168,
        1,
        1
      ],
      "dns": [
        8,
        8,
        8,
        8
      ],
      "ssid": "",
      "password": ""
    },
    "ethernet": {
      "enabled": false,
      "dhcp": true,
      "ip": [
        192,
        168,
        1,
        13
      ],
      "subnet": [
        255,
        255,
        255,
        0
      ],
      "gateway": [
        192,
        168,
        1,
        1
      ],
      "dns": [
        8,
        8,
        8,
        8
      ]
    },
    "auth": {
      "enabled": true,
      "login": "admin",
      "password": "admin"
    },
    "discovery": {
      "enabled": true,
      "interval": 5,
      "port": 12345
    }
  },
  "logging": {
    "level": 3
  },
  "storage": {
    "fs": true,
    "sd": {
      "enabled": false,
      "bus": "spi",
      "cs": 0,
      "clk": 0,
      "cmd": 0,
      "d0": 0,
      "frequency": 4000
    }
  },
  "usb": {
    "uartBridge": {
      "tx": 17,
      "rx": 18,
      "en": 4,
      "boot": 5
    }
  },
  "script": {
    "maxCodeBytes": 512,
    "cacheSlots": 6,
    "maxSavedScripts": 15,
    "maxScripts": 15,
    "maxContexts": 15,
    "stackSize": 64,
    "scratchBytes": 256,
    "maxCallDepth": 4,
    "vars": {
      "u": 10,
      "i": 10,
      "f": 5,
      "s": 2,
      "a": 5,
      "p": 40,
      "e": 4,
      "c": 4
    },
    "maxStringLen": 32,
    "maxArrayLen": 64,
    "maxPwmValue": 255,
    "maxExternalFunctions": 20,
    "maxFunctionParams": 5,
    "maxCallParams": 4,
    "maxEventParams": 4,
    "varPoolBytes": 3072,
    "instrPerTick": 32,
    "usPerTick": 300,
    "updateBudgetUs": 3000,
    "events": [
      {
        "id": 1,
        "name": "btn",
        "args": [
          "gpio",
          "value"
        ],
        "params": 2,
        "dynamicArgs": false,
        "description": "button edge",
        "requires": null
      },
      {
        "id": 2,
        "name": "btn_c",
        "args": [
          "gpio",
          "value",
          "count"
        ],
        "params": 3,
        "dynamicArgs": false,
        "description": "button click",
        "requires": null
      },
      {
        "id": 3,
        "name": "btn_l",
        "args": [
          "gpio",
          "value"
        ],
        "params": 2,
        "dynamicArgs": false,
        "description": "button long press",
        "requires": null
      },
      {
        "id": 4,
        "name": "btn_r",
        "args": [
          "gpio",
          "value"
        ],
        "params": 2,
        "dynamicArgs": false,
        "description": "button hold repeat",
        "requires": null
      },
      {
        "id": 6,
        "name": "time",
        "args": [
          "hours",
          "minutes"
        ],
        "params": 2,
        "dynamicArgs": false,
        "description": "uptime clock",
        "requires": null
      },
      {
        "id": 10,
        "name": "udp",
        "args": [
          "peer",
          "type",
          "size"
        ],
        "params": 3,
        "dynamicArgs": false,
        "description": "UDP packet",
        "requires": null
      },
      {
        "id": 30,
        "name": "remote",
        "args": [],
        "params": 0,
        "dynamicArgs": true,
        "description": "remote event from peer",
        "requires": null
      },
      {
        "id": 32,
        "name": "zigbee_state",
        "args": [
          "source",
          "value"
        ],
        "params": 2,
        "dynamicArgs": false,
        "description": "Zigbee light on/off state change",
        "requires": null
      }
    ],
    "functions": [
      {
        "id": 1,
        "name": "fade",
        "minArgs": 3,
        "maxArgs": 3,
        "ret": "int",
        "description": "PWM fade",
        "requires": null
      },
      {
        "id": 2,
        "name": "udp",
        "minArgs": 2,
        "maxArgs": 2,
        "ret": "int",
        "description": "send UDP data",
        "requires": null
      },
      {
        "id": 3,
        "name": "subscribe",
        "minArgs": 2,
        "maxArgs": 3,
        "ret": "int",
        "description": "subscribe to peer event",
        "requires": null
      },
      {
        "id": 4,
        "name": "unsubscribe",
        "minArgs": 1,
        "maxArgs": 2,
        "ret": "int",
        "description": "unsubscribe from peer event",
        "requires": null
      },
      {
        "id": 5,
        "name": "emit",
        "minArgs": 2,
        "maxArgs": 2,
        "ret": "int",
        "description": "publish typed event",
        "requires": null
      },
      {
        "id": 8,
        "name": "getData",
        "minArgs": 1,
        "maxArgs": 1,
        "ret": "any",
        "description": "read event payload",
        "requires": null
      },
      {
        "id": 14,
        "name": "ds",
        "minArgs": 1,
        "maxArgs": 1,
        "ret": "float",
        "description": "Dallas temperature",
        "requires": null
      },
      {
        "id": 15,
        "name": "dsCount",
        "minArgs": 0,
        "maxArgs": 0,
        "ret": "uint",
        "description": "Dallas sensor count",
        "requires": null
      },
      {
        "id": 26,
        "name": "zigbeeOn",
        "minArgs": 0,
        "maxArgs": 0,
        "ret": "int",
        "description": "turn Zigbee light on",
        "requires": null
      },
      {
        "id": 27,
        "name": "zigbeeOff",
        "minArgs": 0,
        "maxArgs": 0,
        "ret": "int",
        "description": "turn Zigbee light off",
        "requires": null
      },
      {
        "id": 28,
        "name": "zigbeeToggle",
        "minArgs": 0,
        "maxArgs": 0,
        "ret": "int",
        "description": "toggle Zigbee light",
        "requires": null
      },
      {
        "id": 29,
        "name": "zigbeeRejoin",
        "minArgs": 0,
        "maxArgs": 0,
        "ret": "int",
        "description": "start Zigbee network steering",
        "requires": null
      },
      {
        "id": 30,
        "name": "zigbeeReset",
        "minArgs": 0,
        "maxArgs": 0,
        "ret": "int",
        "description": "reset Zigbee network and restart",
        "requires": null
      },
      {
        "id": 31,
        "name": "zigbeeConnected",
        "minArgs": 0,
        "maxArgs": 0,
        "ret": "int",
        "description": "Zigbee network connection state",
        "requires": null
      },
      {
        "id": 32,
        "name": "zigbeeLevel",
        "minArgs": 1,
        "maxArgs": 1,
        "ret": "int",
        "description": "set Zigbee light brightness (0-254)",
        "requires": null
      },
      {
        "id": 33,
        "name": "zigbeeColor",
        "minArgs": 3,
        "maxArgs": 3,
        "ret": "int",
        "description": "set Zigbee light RGB color (0-255)",
        "requires": null
      },
      {
        "id": 34,
        "name": "zigbeeAdc",
        "minArgs": 0,
        "maxArgs": 0,
        "ret": "int",
        "description": "read ADC GPIO0 raw value (0-4095)",
        "requires": null
      }
    ]
  },
  "web": {
    "pages": {
      "gpio": true,
      "settings": true,
      "storage": true,
      "usb": false
    },
    "dashboard": {
      "cards": [
        "button",
        "date",
        "dimmer",
        "info",
        "input",
        "list",
        "chart"
      ]
    },
    "locales": [
      "ru",
      "en"
    ],
    "menu": [
      {
        "name": "menu.home",
        "icon": "home",
        "path": "/"
      },
      {
        "name": "menu.dashboard",
        "icon": "dashboard",
        "path": "/dashboard/"
      },
      {
        "name": "menu.settings",
        "icon": "settings",
        "path": "/device/settings/"
      },
      {
        "name": "menu.fs",
        "icon": "storage",
        "path": "/device/storage/"
      },
      {
        "name": "menu.script",
        "icon": "script",
        "path": "/script/"
      },
      {
        "name": "GPIO",
        "icon": "gpio",
        "path": "/device/gpio/"
      },
      {
        "name": "menu.zigbee",
        "icon": "wifi",
        "path": "/device/zigbee/"
      }
    ]
  }
} as const;

export const VUESP_FEATURES = VUESP_CONFIG.features;
export const VUESP_STORAGE = VUESP_CONFIG.storage;
export const VUESP_PAGES = VUESP_CONFIG.web.pages;
export const VUESP_MENU = VUESP_CONFIG.web.menu;
