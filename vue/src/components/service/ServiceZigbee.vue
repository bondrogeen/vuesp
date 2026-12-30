<script setup lang="ts">
import { computed, ref, watch } from 'vue';

import {
  VAlert,
  VBadge,
  VButton,
  VCard,
  VColorInput,
  VIcon,
  VSlider,
} from 'vuesp-components/components';

import { CMD, KEY } from '@/generated/protocol';
import type { IZigbee } from '@/generated/protocol';
import { useConnection } from '@/composables/useConnection';
import { useLocale } from '@/composables/useLocale';

const ZIGBEE_FLAG_STEERING = 1 << 0;
const ZIGBEE_FLAG_WIFI_ENABLED = 1 << 1;
const ZIGBEE_FLAG_PAIRED = 1 << 2;
const ZIGBEE_ROLE_ROUTER = 1;
const ZIGBEE_ROLE_END_DEVICE = 2;
const ZIGBEE_WIFI_SETTING_ZIGBEE_ONLY = 0;
const ZIGBEE_STATUS_OK = 0;
const ZIGBEE_STATUS_INVALID = 1;
const ZIGBEE_STATUS_NOT_READY = 2;
const ZIGBEE_STATUS_ERROR = 3;
const ZIGBEE_LEVEL_MAX = 254;
const ZIGBEE_ADC_MAX_RAW = 4095;
const ZIGBEE_PERCENT_MAX = 100;
const ZIGBEE_COLOR_RADIX = 16;
const ZIGBEE_COLOR_CHANNEL_STEP = 2;
const HEX16_DIGITS = 4;
const HEX8_DIGITS = 2;

interface IInfoRow {
  label: string;
  value: string | number;
  mono?: boolean;
}

const ROLE_KEYS: Record<number, string> = {
  [ZIGBEE_ROLE_ROUTER]: 'zigbee.router',
  [ZIGBEE_ROLE_END_DEVICE]: 'zigbee.endDevice',
};

const ROLE_SETTING_KEYS: Record<number, string> = {
  [ZIGBEE_ROLE_ROUTER]: 'zigbee.roleRouter',
  [ZIGBEE_ROLE_END_DEVICE]: 'zigbee.roleEndDevice',
};

const STATUS_ERROR_KEYS: Record<number, string> = {
  [ZIGBEE_STATUS_INVALID]: 'zigbee.errorInvalid',
  [ZIGBEE_STATUS_NOT_READY]: 'zigbee.errorNotReady',
  [ZIGBEE_STATUS_ERROR]: 'zigbee.errorError',
};

const formatHex = (value: number, digits: number): string =>
  `0x${value.toString(16).toUpperCase().padStart(digits, '0')}`;

const formatByteHex = (value: number): string =>
  value.toString(16).toUpperCase().padStart(HEX8_DIGITS, '0');

const formatIeee = (bytes: number[]): string =>
  bytes.length
    ? bytes.map((byte) => byte.toString(16).toUpperCase().padStart(HEX8_DIGITS, '0')).join(':')
    : '—';

const parseHexChannel = (hex: string, offset: number): number => {
  const value = Number.parseInt(hex.slice(offset, offset + ZIGBEE_COLOR_CHANNEL_STEP), ZIGBEE_COLOR_RADIX);
  return Number.isFinite(value) ? value : 0;
};

const normalizeHex = (value: string): string => {
  const normalized = value.trim().toLowerCase();
  if (/^#[0-9a-f]{6}$/.test(normalized)) return normalized;
  if (/^#[0-9a-f]{3}$/.test(normalized)) {
    const [, r, g, b] = normalized;
    return `#${r}${r}${g}${g}${b}${b}`;
  }
  return '';
};

const { main, onSend } = useConnection((send) => {
  send(KEY.ZIGBEE, { command: CMD.GET });
});

const { $t } = useLocale();

const isResetConfirm = ref(false);
const isResetSent = ref(false);

const zigbee = computed<IZigbee>(() => main.value.zigbee);
const isConnected = computed(() => zigbee.value.connected !== 0);
const isSteering = computed(() => (zigbee.value.flags & ZIGBEE_FLAG_STEERING) !== 0);
const isWifiEnabled = computed(() => (zigbee.value.flags & ZIGBEE_FLAG_WIFI_ENABLED) !== 0);
const isPaired = computed(() => (zigbee.value.flags & ZIGBEE_FLAG_PAIRED) !== 0);
const isOn = computed(() => zigbee.value.onOff !== 0);
const statusLabel = computed(() => {
  if (isSteering.value) return $t('zigbee.joining');
  return isConnected.value ? $t('zigbee.connected') : $t('zigbee.disconnected');
});
const statusBadgeColor = computed<'gray' | 'green' | 'amber'>(() => {
  if (isSteering.value) return 'amber';
  return isConnected.value ? 'green' : 'gray';
});
const roleLabel = computed(() => {
  const key = ROLE_KEYS[zigbee.value.role];
  return key ? $t(key) : String(zigbee.value.role);
});
const roleSettingLabel = computed(() => {
  const key = ROLE_SETTING_KEYS[zigbee.value.roleSetting];
  return key ? $t(key) : String(zigbee.value.roleSetting);
});
const wifiModeLabel = computed(() => {
  const wifiEnabled = isWifiEnabled.value && zigbee.value.wifiSetting !== ZIGBEE_WIFI_SETTING_ZIGBEE_ONLY;
  return wifiEnabled ? $t('zigbee.wifiBoth') : $t('zigbee.wifiZigbeeOnly');
});
const pairedLabel = computed(() => (isPaired.value ? $t('zigbee.paired') : $t('zigbee.notPaired')));
const errorText = computed(() => {
  if (zigbee.value.status === ZIGBEE_STATUS_OK) return '';
  return $t(STATUS_ERROR_KEYS[zigbee.value.status] ?? 'zigbee.errorError');
});
const panIdLabel = computed(() => formatHex(zigbee.value.panId, HEX16_DIGITS));
const shortAddrLabel = computed(() => formatHex(zigbee.value.shortAddr, HEX16_DIGITS));
const ieeeLabel = computed(() => formatIeee(zigbee.value.ieee));
const brightnessPercent = computed(() =>
  Math.round((zigbee.value.level * ZIGBEE_PERCENT_MAX) / ZIGBEE_LEVEL_MAX),
);
const colorHex = computed(
  () =>
    `#${formatByteHex(zigbee.value.colorR)}${formatByteHex(zigbee.value.colorG)}${formatByteHex(zigbee.value.colorB)}`,
);
const adcPercentLabel = computed(() =>
  ((zigbee.value.adcRaw / ZIGBEE_ADC_MAX_RAW) * ZIGBEE_PERCENT_MAX).toFixed(1),
);
const infoRows = computed<IInfoRow[]>(() => [
  { label: $t('zigbee.role'), value: roleLabel.value },
  { label: $t('zigbee.roleSetting'), value: roleSettingLabel.value },
  { label: $t('zigbee.wifiMode'), value: wifiModeLabel.value },
  { label: $t('zigbee.paired'), value: pairedLabel.value },
  { label: $t('zigbee.panId'), value: panIdLabel.value, mono: true },
  { label: $t('zigbee.channel'), value: zigbee.value.channel },
  { label: $t('zigbee.shortAddr'), value: shortAddrLabel.value, mono: true },
  { label: $t('zigbee.brightness'), value: `${brightnessPercent.value}%` },
]);

const brightness = ref(0);
const brightnessEditing = ref(false);
const colorValue = ref('#000000');
const colorEditing = ref(false);

watch(brightnessPercent, (value) => {
  if (!brightnessEditing.value) brightness.value = value;
}, { immediate: true });

watch(colorHex, (value) => {
  if (!colorEditing.value) colorValue.value = value;
}, { immediate: true });

const onRefresh = (): void => {
  isResetSent.value = false;
  onSend(KEY.ZIGBEE, { command: CMD.GET });
};

const onSetOnOff = (onOff: 0 | 1): void => {
  onSend(KEY.ZIGBEE, { command: CMD.SET, onOff });
};

const onToggle = (): void => {
  onSend(KEY.ZIGBEE, { command: CMD.CHANGE });
};

const onBrightnessChange = (): void => {
  const level = Math.round((brightness.value * ZIGBEE_LEVEL_MAX) / ZIGBEE_PERCENT_MAX);
  onSend(KEY.ZIGBEE, { command: CMD.LEVEL, level });
  brightnessEditing.value = false;
};

const onColorChange = (): void => {
  const hex = normalizeHex(colorValue.value);
  if (hex) {
    const raw = hex.slice(1);
    onSend(KEY.ZIGBEE, {
      command: CMD.COLOR,
      colorR: parseHexChannel(raw, 0),
      colorG: parseHexChannel(raw, ZIGBEE_COLOR_CHANNEL_STEP),
      colorB: parseHexChannel(raw, ZIGBEE_COLOR_CHANNEL_STEP * 2),
    });
  }
  colorEditing.value = false;
};

const onRejoin = (): void => {
  onSend(KEY.ZIGBEE, { command: CMD.WRITE });
};

const onResetRequest = (): void => {
  isResetConfirm.value = true;
  isResetSent.value = false;
};

const onResetCancel = (): void => {
  isResetConfirm.value = false;
  isResetSent.value = false;
};

const onResetConfirm = (): void => {
  onSend(KEY.ZIGBEE, { command: CMD.RESTORE });
  isResetConfirm.value = false;
  isResetSent.value = true;
};
</script>

<template>
  <div class="space-y-4 pb-10">
    <VCard :title="$t('zigbee.title')">
      <div class="space-y-4">
        <div class="flex flex-wrap items-center justify-between gap-4">
          <div class="flex flex-wrap items-center gap-2">
            <VBadge :color="statusBadgeColor" size="md">{{ statusLabel }}</VBadge>
            <span class="text-sm text-gray-dark-25 dark:text-gray-main">
              · {{ $t('zigbee.state') }}: {{ isOn ? $t('zigbee.on') : $t('zigbee.off') }}
            </span>
          </div>

          <VButton
            size="sm"
            variant="soft"
            color="gray"
            :title="$t('zigbee.refresh')"
            :aria-label="$t('zigbee.refresh')"
            @click="onRefresh"
          >
            <VIcon name="refresh" :size="16" />
          </VButton>
        </div>

        <VAlert v-if="errorText" variant="error">{{ errorText }}</VAlert>

        <dl class="grid grid-cols-1 gap-2 text-sm sm:grid-cols-2 sm:gap-x-4">
          <div v-for="row in infoRows" :key="row.label" class="flex items-center justify-between gap-4">
            <dt class="text-gray-dark-25 dark:text-gray-main">{{ row.label }}</dt>
            <dd :class="{ 'font-mono': row.mono }">{{ row.value }}</dd>
          </div>
          <div class="flex items-center justify-between gap-4">
            <dt class="text-gray-dark-25 dark:text-gray-main">{{ $t('zigbee.color') }}</dt>
            <dd class="flex items-center gap-2">
              <span
                class="size-4 shrink-0 rounded-sm border border-gray-light-10 dark:border-gray-dark-30"
                :style="{ backgroundColor: colorHex }"
              />
              <span class="font-mono">{{ colorHex }}</span>
            </dd>
          </div>
          <div class="flex items-center justify-between gap-4 sm:col-span-2">
            <dt class="shrink-0 text-gray-dark-25 dark:text-gray-main">{{ $t('zigbee.adc') }}</dt>
            <dd class="min-w-0 truncate font-mono" :title="`${zigbee.adcRaw} / ${ZIGBEE_ADC_MAX_RAW}`">
              {{ $t('zigbee.adcValue') }}: {{ zigbee.adcRaw }} / {{ ZIGBEE_ADC_MAX_RAW }} ({{ adcPercentLabel }}%)
            </dd>
          </div>
          <div class="flex items-center justify-between gap-4 sm:col-span-2">
            <dt class="shrink-0 text-gray-dark-25 dark:text-gray-main">{{ $t('zigbee.ieee') }}</dt>
            <dd class="min-w-0 truncate font-mono" :title="ieeeLabel">{{ ieeeLabel }}</dd>
          </div>
        </dl>

        <div class="flex flex-wrap gap-2">
          <VButton color="amber" variant="soft" @click="onRejoin">
            <VIcon name="wifi" :size="16" />
            {{ $t('zigbee.rejoin') }}
          </VButton>
          <VButton color="red" variant="ghost" :disabled="isResetConfirm" @click="onResetRequest">
            <VIcon name="trash" :size="16" />
            {{ $t('zigbee.reset') }}
          </VButton>
        </div>

        <VAlert v-if="isResetConfirm" variant="error">
          <div class="flex flex-col gap-2 sm:flex-row sm:items-center sm:justify-between">
            <p>{{ $t('zigbee.resetConfirm') }}</p>
            <div class="flex flex-wrap gap-2">
              <VButton size="sm" color="red" variant="solid" @click="onResetConfirm">
                <VIcon name="check" :size="16" />
                {{ $t('zigbee.resetYes') }}
              </VButton>
              <VButton size="sm" color="gray" variant="soft" @click="onResetCancel">
                <VIcon name="close" :size="16" />
                {{ $t('zigbee.resetNo') }}
              </VButton>
            </div>
          </div>
        </VAlert>

        <VAlert v-if="isResetSent" variant="warning">{{ $t('zigbee.rebootHint') }}</VAlert>

        <VAlert variant="info">
          <div class="space-y-1 text-xs">
            <p>{{ $t('zigbee.joinHint') }}</p>
            <p>{{ $t('zigbee.buttonHint') }}</p>
            <p>{{ $t('zigbee.wifiEnableHint') }}</p>
            <p>{{ $t('zigbee.ledHint') }}</p>
            <p>{{ $t('zigbee.adcHint') }}</p>
            <p>{{ $t('zigbee.resetHint') }}</p>
          </div>
        </VAlert>
      </div>
    </VCard>

    <VCard :title="$t('zigbee.light')">
      <div class="space-y-4">
        <div class="flex flex-wrap gap-2">
          <VButton color="green" variant="soft" @click="onSetOnOff(1)">
            <VIcon name="bulb" :size="16" />
            {{ $t('zigbee.onAction') }}
          </VButton>
          <VButton color="blue" variant="soft" @click="onSetOnOff(0)">
            {{ $t('zigbee.offAction') }}
          </VButton>
          <VButton color="cyan" variant="soft" @click="onToggle">
            {{ $t('zigbee.toggle') }}
          </VButton>
        </div>

        <div class="grid grid-cols-1 gap-4 sm:grid-cols-2">
          <div
            class="block"
            @focusin="brightnessEditing = true"
            @pointerdown="brightnessEditing = true"
            @change="onBrightnessChange"
            @focusout="brightnessEditing = false"
          >
            <VSlider
              v-model="brightness"
              :label="$t('zigbee.brightness')"
              :min="0"
              :max="100"
              :step="1"
              show-value
            />
          </div>

          <div
            class="block"
            @focusin="colorEditing = true"
            @pointerdown="colorEditing = true"
            @change="onColorChange"
            @focusout="colorEditing = false"
          >
            <VColorInput v-model="colorValue" :label="$t('zigbee.color')" show-hex />
          </div>
        </div>
      </div>
    </VCard>
  </div>
</template>
