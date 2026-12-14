#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Adapt the F21 USA 6.1.3 IMS call sites to the Android 17 telephony APIs."""
from pathlib import Path
import argparse


def adapt(root):
    # Match the F21 disassembly exactly. Avoid rewriting bundled framework classes.
    base = root / 'smali/com/mediatek'
    edits = {}

    def replace(name, old, new, count=1):
        path = base / ((name if name.startswith('wfo/') else 'ims/' + name) + '.smali')
        text = edits.get(path) or path.read_text()
        if text.count(old) != count:
            raise ValueError('unexpected IMS input: ' + name)
        edits[path] = text.replace(old, new)

    for name in ('ImsService', 'ImsService$MyHandler', 'config/internal/ImsConfigEventReceiver'):
        replace(name, 'Landroid/telephony/SubscriptionManager;->getSimStateForSlotIndex(I)I',
                'Landroid/telephony/TelephonyManager;->getSimStateForSlotIndex(I)I')

    # Stock newFromCDS and Android 17 createFromPdu both call the GSM
    # parsePdu(byte[]) parser on the full input, including the SMSC field.
    gsm = 'Lcom/android/internal/telephony/gsm/SmsMessage;'
    replace('feature/MtkImsSmsImpl', gsm + '->newFromCDS([B)' + gsm,
            gsm + '->createFromPdu([B)' + gsm)

    ril = 'ril/ImsRadioIndication'
    replace(ril, 'Lcom/android/internal/telephony/RIL;->arrayListToPrimitiveArray(Ljava/util/ArrayList;)[B',
            'Lcom/android/internal/telephony/RILUtils;->arrayListToPrimitiveArray(Ljava/util/ArrayList;)[B', 2)

    # Match Android 17 MessagingIndication.cdmaNewSms and RILUtils.
    replace(ril, '''invoke-static {p2}, Lcom/android/internal/telephony/cdma/SmsMessageConverter;->newSmsMessageFromCdmaSmsMessage(Landroid/hardware/radio/V1_0/CdmaSmsMessage;)Landroid/telephony/SmsMessage;

    move-result-object v0''', '''invoke-static {p2}, Lcom/android/internal/telephony/RILUtils;->convertHalCdmaSmsMessage(Landroid/hardware/radio/V1_0/CdmaSmsMessage;)Lcom/android/internal/telephony/cdma/SmsMessage;

    move-result-object v1
    new-instance v0, Landroid/telephony/SmsMessage;
    invoke-direct {v0, v1}, Landroid/telephony/SmsMessage;-><init>(Lcom/android/internal/telephony/SmsMessageBase;)V''')

    # The current method refreshes the subscription config on every call.
    replace('plugin/impl/ImsManagerOemPluginBase',
            'invoke-static {p1, p2, p3}, Lcom/android/ims/ImsManager;->updateImsServiceConfig(Landroid/content/Context;IZ)V',
            '''invoke-static {p1, p2}, Lcom/android/ims/ImsManager;->getInstance(Landroid/content/Context;I)Lcom/android/ims/ImsManager;
    move-result-object p1
    invoke-virtual {p1}, Lcom/android/ims/ImsManager;->updateImsServiceConfig()V''')

    # Android 17 returns a platform ImsManager. The stock vendor subclass
    # forwards (phoneId, errorCode) through MtkImsService to this singleton.
    # Restore v11 for the platform ImsManager calls later in this block.
    replace('wfo/impl/WfcHandler',
            '''invoke-static {v11, v10}, Lcom/android/ims/ImsManager;->getInstance(Landroid/content/Context;I)Lcom/android/ims/ImsManager;

    move-result-object v11

    .line 576
    .local v11, "mgr":Lcom/android/ims/ImsManager;
    move-object v12, v11

    check-cast v12, Lcom/mediatek/ims/internal/MtkImsManager;

    invoke-virtual {v12, v7}, Lcom/mediatek/ims/internal/MtkImsManager;->setWfcRegErrorCode(I)V''',
            '''invoke-static {v11}, Lcom/mediatek/ims/ImsService;->getInstance(Landroid/content/Context;)Lcom/mediatek/ims/ImsService;
    move-result-object v12
    invoke-virtual {v12, v10, v7}, Lcom/mediatek/ims/ImsService;->setWfcRegErrorCode(II)V
    invoke-static {v11, v10}, Lcom/android/ims/ImsManager;->getInstance(Landroid/content/Context;I)Lcom/android/ims/ImsManager;
    move-result-object v11''')

    # CryptKeeper's temporary framework existed only during full-disk
    # decryption. Android 17 uses file encryption, including during Direct
    # Boot. Keep both normal Wi-Fi initialization paths available then.
    for handler in ('WifiPdnHandler', 'WfcHandler'):
        replace('wfo/impl/' + handler,
                'invoke-static {}, Landroid/os/storage/StorageManager;->inCryptKeeperBounce()Z\n\n    move-result v0',
                'const/4 v0, 0x0')

    for adapter, occurrences in (('ril/ImsRILAdapter', 12), ('wfo/ril/MwiRIL', 8)):
        for suffix, count in (('', occurrences), ('$RilHandler', 2)):
            replace(adapter + suffix, 'Lcom/android/internal/telephony/metrics/TelephonyMetrics;',
                    'Lorg/lineageos/f21/ims/RadioMetrics;', count)

    marker = 'const-string v0, "ImsApp onCreate begin"'
    replace('ImsApp', marker, 'invoke-static {p0}, Lorg/lineageos/f21/ims/DataAssist;'
            '->start(Landroid/content/Context;)V\n\n    ' + marker)

    for path, text in edits.items():
        path.write_text(text)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('decoded', type=Path)
    adapt(parser.parse_args().decoded)
