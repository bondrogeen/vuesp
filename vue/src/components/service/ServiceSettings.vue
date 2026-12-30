<script setup lang="ts">
import { computed, reactive, ref, watch } from 'vue';
import { useFetch } from '@vueuse/core';

import { ServiceSettings } from 'vuesp-components/device';
import type { IDeviceServiceContext, ISettings, IServiceSettingsProps } from 'vuesp-components/device';
import { VAlert, VButton, VCard, VIcon, VSelect } from 'vuesp-components/components';

import { CMD, KEY } from '@/generated/protocol';
import type { IZigbee } from '@/generated/protocol';
import { useConnection } from '@/composables/useConnection';
import { useLocale } from '@/composables/useLocale';
import { useProjectConfig } from '@/composables/useProjectConfig';
import { API } from '@/utils/const';

const ZIGBEE_ROLE_ROUTER = 1;
const ZIGBEE_ROLE_END_DEVICE = 2;
const ZIGBEE_WIFI_SETTING_ON = 1;
const ZIGBEE_WIFI_SETTING_ZIGBEE_ONLY = 0;

interface ISelectItem {
  name: string;
  value: number;
}

const ROLE_SETTING_KEYS: Record<number, string> = {
  [ZIGBEE_ROLE_ROUTER]: 'zigbee.roleRouter',
  [ZIGBEE_ROLE_END_DEVICE]: 'zigbee.roleEndDevice',
};

const listeners = new Set<(key: string, data?: unknown) => void>();

const { features } = useProjectConfig();

const { settings, main, dialogInfo, onSend, onDialog } = useConnection(
  (send) => {
    if (features.zigbee) send(KEY.ZIGBEE, { command: CMD.GET });
  },
  (message) => {
    for (const listener of listeners) listener(String(message.key), message.object);
  },
);

const { $t, getLocale, setLocale, list } = useLocale();

const settingsState = reactive<ISettings>({
  wifiDhcp: 1,
  wifiMode: 0,
  authMode: 0,
  version: 0,
  device: 0,
  discovery: 0,
  discoveryInterval: 5,
  discoveryPort: 12345,
  wifiIp: [0, 0, 0, 0],
  wifiSubnet: [0, 0, 0, 0],
  wifiGateway: [0, 0, 0, 0],
  wifiDns: [0, 0, 0, 0],
  wifiSsid: '',
  wifiPass: '',
  authLogin: '',
  authPass: '',
  ethEnabled: 0,
  ethDhcp: 1,
  ethIp: [0, 0, 0, 0],
  ethSubnet: [0, 0, 0, 0],
  ethGateway: [0, 0, 0, 0],
  ethDns: [0, 0, 0, 0],
});

watch(() => settings.value, value => Object.assign(settingsState, value), { immediate: true, deep: true });

const zigbee = computed<IZigbee>(() => main.value.zigbee);
const roleSetting = ref(zigbee.value.roleSetting);
const wifiSetting = ref(zigbee.value.wifiSetting);
const isConfigSent = ref(false);

const roleItems = computed<ISelectItem[]>(() => [
  { name: $t('zigbee.roleRouter'), value: ZIGBEE_ROLE_ROUTER },
  { name: $t('zigbee.roleEndDevice'), value: ZIGBEE_ROLE_END_DEVICE },
]);

const wifiItems = computed<ISelectItem[]>(() => [
  { name: $t('zigbee.wifiBoth'), value: ZIGBEE_WIFI_SETTING_ON },
  { name: $t('zigbee.wifiZigbeeOnly'), value: ZIGBEE_WIFI_SETTING_ZIGBEE_ONLY },
]);

const roleSettingName = computed(() => {
  const key = ROLE_SETTING_KEYS[roleSetting.value];
  return key ? $t(key) : String(roleSetting.value);
});

const wifiSettingName = computed(() =>
  wifiSetting.value === ZIGBEE_WIFI_SETTING_ON ? $t('zigbee.wifiBoth') : $t('zigbee.wifiZigbeeOnly'),
);

watch(
  () => zigbee.value.roleSetting,
  (value) => {
    roleSetting.value = value;
  },
  { immediate: true },
);

watch(
  () => zigbee.value.wifiSetting,
  (value) => {
    wifiSetting.value = value;
  },
  { immediate: true },
);

const onConfigChanged = (): void => {
  isConfigSent.value = false;
};

const onRoleSettingChange = (item: ISelectItem): void => {
  roleSetting.value = item.value;
  onConfigChanged();
};

const onWifiSettingChange = (item: ISelectItem): void => {
  wifiSetting.value = item.value;
  onConfigChanged();
};

const onApplyConfig = (): void => {
  onSend(KEY.ZIGBEE, {
    command: CMD.CONFIG,
    roleSetting: roleSetting.value,
    wifiSetting: wifiSetting.value,
  });
  isConfigSent.value = true;
};

const onMessages = (listener: (key: string, data?: unknown) => void): (() => void) => {
  listeners.add(listener);
  return () => listeners.delete(listener);
};

const onFlash = async (body: FormData): Promise<unknown> => {
  const { data } = await useFetch(`${API}/update`, { body }).post().json();
  return data.value;
};

const context: IServiceSettingsProps['context'] = {
  main: main.value as unknown as IDeviceServiceContext['main'],
  enums: { KEY, CMD: {}, PORT: {} },
  send: (key, data) => onSend(KEY[key as keyof typeof KEY], data),
  t: $t,
  settings: settingsState,
  features: features as unknown as IDeviceServiceContext['features'] ?? {},
  locales: list,
  locale: getLocale() === 'ru' ? 'ru' : 'en',
  setLocale,
  onDialog: request => onDialog({ ...request }),
  onMessages,
  onFlash,
  onShowInfo: () => { dialogInfo.value = true; },
};
</script>

<template>
  <div class="space-y-4">
    <ServiceSettings :context="context" />

    <VCard v-if="features.zigbee" :title="$t('zigbee.settings')">
      <div class="space-y-4">
        <div class="grid grid-cols-1 gap-4 sm:grid-cols-2">
          <VSelect
            hide-message
            :model-value="roleSettingName"
            :items="roleItems"
            :label="$t('zigbee.roleSetting')"
            @change="onRoleSettingChange"
          />

          <VSelect
            hide-message
            :model-value="wifiSettingName"
            :items="wifiItems"
            :label="$t('zigbee.wifiMode')"
            @change="onWifiSettingChange"
          />
        </div>

        <VButton color="blue" variant="soft" @click="onApplyConfig">
          <VIcon name="save" :size="16" />
          {{ $t('zigbee.apply') }}
        </VButton>

        <p class="text-xs text-gray-dark-25 dark:text-gray-main">
          {{ $t('zigbee.applyHint') }}
        </p>

        <VAlert v-if="roleSetting === ZIGBEE_ROLE_END_DEVICE" variant="info">
          {{ $t('zigbee.roleHint') }}
        </VAlert>

        <VAlert v-if="wifiSetting === ZIGBEE_WIFI_SETTING_ZIGBEE_ONLY" variant="warning">
          {{ $t('zigbee.wifiOnlyHint') }}
        </VAlert>

        <VAlert v-if="isConfigSent" variant="warning">{{ $t('zigbee.rebootHint') }}</VAlert>
      </div>
    </VCard>
  </div>
</template>
