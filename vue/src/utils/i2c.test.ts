import test from 'node:test';
import assert from 'node:assert/strict';

import {
  I2C_ADDRESS_MAX,
  I2C_ADDRESS_MIN,
  I2C_KHZ_DEFAULT,
  I2C_KHZ_PRESETS,
  I2C_MAX_BYTES,
  formatI2cBytes,
  formatI2cHex,
  isI2cKhzValid,
  normalizeI2cKhz,
  parseI2cHexBytes,
  parseI2cNumber,
  resolveI2cPins,
} from './i2c.ts';

test('parseI2cNumber parses decimal and hex values', () => {
  assert.equal(parseI2cNumber('24'), 24);
  assert.equal(parseI2cNumber(' 0x18 '), 0x18);
  assert.equal(parseI2cNumber('0XFF'), 0xff);
  assert.equal(parseI2cNumber('0'), 0);
  assert.equal(parseI2cNumber('0x0'), 0);
});

test('parseI2cNumber rejects malformed input', () => {
  assert.equal(parseI2cNumber(''), null);
  assert.equal(parseI2cNumber('   '), null);
  assert.equal(parseI2cNumber('0x'), null);
  assert.equal(parseI2cNumber('-1'), null);
  assert.equal(parseI2cNumber('12abc'), null);
  assert.equal(parseI2cNumber('1.5'), null);
  assert.equal(parseI2cNumber('0xGG'), null);
  assert.equal(parseI2cNumber('+5'), null);
});

test('formatI2cHex formats lowercase with at least two digits', () => {
  assert.equal(formatI2cHex(0x18), '0x18');
  assert.equal(formatI2cHex(0), '0x00');
  assert.equal(formatI2cHex(0x0a), '0x0a');
  assert.equal(formatI2cHex(0xff), '0xff');
});

test('parseI2cHexBytes parses mixed separators and 0x prefixes', () => {
  assert.deepEqual(parseI2cHexBytes('01 0A FF'), [1, 10, 255]);
  assert.deepEqual(parseI2cHexBytes('0x01,0x02;ff'), [1, 2, 255]);
  assert.deepEqual(parseI2cHexBytes('  a\tb  '), [10, 11]);
});

test('parseI2cHexBytes rejects empty, invalid and oversized input', () => {
  assert.equal(parseI2cHexBytes(''), null);
  assert.equal(parseI2cHexBytes('   '), null);
  assert.equal(parseI2cHexBytes('0x'), null);
  assert.equal(parseI2cHexBytes('100'), null);
  assert.equal(parseI2cHexBytes('0x100'), null);
  assert.equal(parseI2cHexBytes('ZZ'), null);

  const tooMany = Array.from({ length: I2C_MAX_BYTES + 1 }, () => '00').join(' ');
  assert.equal(parseI2cHexBytes(tooMany), null);

  const max = Array.from({ length: I2C_MAX_BYTES }, () => '00').join(' ');
  assert.equal(parseI2cHexBytes(max)?.length, I2C_MAX_BYTES);
});

test('formatI2cBytes formats uppercase hex separated by spaces', () => {
  assert.equal(formatI2cBytes([1, 10, 255]), '01 0A FF');
  assert.equal(formatI2cBytes([]), '');
});

test('address range constants cover the valid 7-bit range', () => {
  assert.equal(I2C_ADDRESS_MIN, 0x08);
  assert.equal(I2C_ADDRESS_MAX, 0x77);
});

test('resolveI2cPins reports an unconfigured bus when no pins are assigned', () => {
  assert.deepEqual(resolveI2cPins({ ports: {} }), {
    sda: null,
    scl: null,
    frequency: null,
    isConfigured: false,
  });
});

test('resolveI2cPins reads nested service pin config', () => {
  const pins = resolveI2cPins({
    servicePins: {
      i2c: { sda: 4, scl: 5, frequency: 400000 },
    },
  });

  assert.deepEqual(pins, { sda: 4, scl: 5, frequency: 400000, isConfigured: true });
});

test('resolveI2cPins reads flat service pins and rejects identical pins', () => {
  const pins = resolveI2cPins({ servicePins: { i2c_sda: 21, i2c_scl: 22, i2c_frequency: 100000 } });
  assert.deepEqual(pins, { sda: 21, scl: 22, frequency: 100000, isConfigured: true });

  const invalid = resolveI2cPins({ servicePins: { sda: 4, scl: 4, frequency: 400000 } });
  assert.equal(invalid.isConfigured, false);
});

test('resolveI2cPins detects service ports by role or owner', () => {
  const pins = resolveI2cPins({
    ports: {
      '4': { gpio: 4, disabled: 1, role: 'i2c_sda' },
      '5': { gpio: 5, disabled: 1, owner: 'i2c', role: 'scl', frequency: 400000 },
    },
  });

  assert.deepEqual(pins, { sda: 4, scl: 5, frequency: 400000, isConfigured: true });
});

test('resolveI2cPins reads numeric protocol roles and uses the default frequency', () => {
  const pins = resolveI2cPins({
    ports: {
      '21': { gpio: 21, disabled: 1, role: 4, channel: 0, owner: 4 },
      '22': { gpio: 22, disabled: 1, role: 5, channel: 0, owner: 4 },
    },
  });

  assert.deepEqual(pins, { sda: 21, scl: 22, frequency: 400000, isConfigured: true });
});

test('resolveI2cPins converts kHz values to Hz', () => {
  const pins = resolveI2cPins({
    servicePins: { i2c: { sda: 4, scl: 5, frequencyKhz: 100 } },
  });

  assert.deepEqual(pins, { sda: 4, scl: 5, frequency: 100000, isConfigured: true });
});

test('resolveI2cPins reads frequencyKhz from I2C config and pins from ports', () => {
  const pins = resolveI2cPins({
    i2c: { frequencyKhz: 100 },
    ports: {
      '21': { gpio: 21, disabled: 1, role: 4, channel: 0, owner: 4 },
      '22': { gpio: 22, disabled: 1, role: 5, channel: 0, owner: 4 },
    },
  });

  assert.deepEqual(pins, { sda: 21, scl: 22, frequency: 100000, isConfigured: true });
});

test('resolveI2cPins ignores legacy port.i2cKhz and uses main.i2c.frequencyKhz', () => {
  const legacyPorts = {
    '21': { gpio: 21, disabled: 1, role: 4, channel: 0, owner: 4, i2cKhz: 100 },
    '22': { gpio: 22, disabled: 1, role: 5, channel: 0, owner: 4, i2cKhz: 100 },
  };

  const fallback = resolveI2cPins({ ports: legacyPorts });
  assert.equal(fallback.frequency, I2C_KHZ_DEFAULT * 1000);

  const configured = resolveI2cPins({ ports: legacyPorts, i2c: { frequencyKhz: 1000 } });
  assert.equal(configured.frequency, 1000000);
});

test('I2C frequency presets validate 100/400/1000 kHz', () => {
  assert.deepEqual([...I2C_KHZ_PRESETS], [100, 400, 1000]);
  assert.equal(isI2cKhzValid(100), true);
  assert.equal(isI2cKhzValid(400), true);
  assert.equal(isI2cKhzValid(1000), true);
  assert.equal(isI2cKhzValid(800), false);
  assert.equal(normalizeI2cKhz(400000), 400);
  assert.equal(normalizeI2cKhz(100), 100);
});
