// SPDX-License-Identifier: Apache-2.0
package org.lineageos.f21.ims;

import java.util.logging.Logger;

/**
 * Process-local IMS request counters for the F21 USA 6.1.3 radio adapters.
 * Android 17 no longer provides their TelephonyMetrics entry points.
 * Keep only totals. Never retain response objects, request serials or SIM data.
 */
public final class RadioMetrics {
    private static final RadioMetrics INSTANCE = new RadioMetrics();
    private static final Logger LOG = Logger.getLogger("F21ImsMetrics");
    private long answers;
    private long messages;
    private long responses;
    private long errors;
    private long timeouts;

    private RadioMetrics() {}

    public static RadioMetrics getInstance() {
        return INSTANCE;
    }

    public synchronized void writeRilAnswer(int slot, int serial) {
        answers++;
    }

    public synchronized void writeRilSendSms(int slot, int serial, int technology, int format) {
        messages++;
    }

    public synchronized void writeOnRilSolicitedResponse(
            int slot, int serial, int error, int request, Object response) {
        responses++;
        if (error != 0) {
            errors++;
        }
        if (error != 0 || responses % 64 == 0) {
            LOG.fine(toString());
        }
    }

    public synchronized void writeOnRilTimeoutResponse(int slot, int serial, int request) {
        timeouts++;
        LOG.fine(toString());
    }

    @Override
    public synchronized String toString() {
        return "answers=" + answers + " messages=" + messages + " responses=" + responses
                + " errors=" + errors + " timeouts=" + timeouts;
    }
}
