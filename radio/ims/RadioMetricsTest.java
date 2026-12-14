// SPDX-License-Identifier: Apache-2.0
package org.lineageos.f21.ims;

public final class RadioMetricsTest {
    public static void main(String[] args) throws InterruptedException {
        RadioMetrics counters = RadioMetrics.getInstance();
        Object response = new Object() {
            @Override
            public String toString() {
                throw new AssertionError("response payload accessed");
            }
        };
        counters.writeRilAnswer(0, 1);
        counters.writeRilSendSms(0, 2, 1, 1);
        counters.writeOnRilTimeoutResponse(0, 2, 1);
        Thread[] threads = new Thread[4];
        for (int i = 0; i < threads.length; i++) {
            threads[i] = new Thread(() -> {
                for (int n = 0; n < 100; n++) {
                    RadioMetrics.getInstance().writeOnRilSolicitedResponse(0, n, n % 2, 1, response);
                }
            });
            threads[i].start();
        }
        for (Thread t : threads) {
            t.join();
        }
        if (!"answers=1 messages=1 responses=400 errors=200 timeouts=1".equals(counters.toString())) {
            throw new AssertionError(counters.toString());
        }
    }
}
