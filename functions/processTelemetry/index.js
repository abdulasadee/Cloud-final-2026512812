
const https = require('https');

function sendToS17LogicApp(urlString, event) {
    return new Promise((resolve, reject) => {
        const url = new URL(urlString);
        const payload = JSON.stringify([event]);

        const req = https.request({
            hostname: url.hostname,
            port: url.port || 443,
            path: url.pathname + url.search,
            method: 'POST',
            headers: {
                'Content-Type': 'application/json',
                'Content-Length': Buffer.byteLength(payload)
            }
        }, (res) => {
            let responseData = '';

            res.on('data', chunk => {
                responseData += chunk;
            });

            res.on('end', () => {
                if (res.statusCode >= 200 && res.statusCode < 300) {
                    resolve(res.statusCode);
                } else {
                    reject(new Error(
                        `Logic App HTTP ${res.statusCode}: ${responseData}`
                    ));
                }
            });
        });

        req.on('error', reject);
        req.write(payload);
        req.end();
    });
}

module.exports = async function (context, eventHubMessages) {

    const docs = [];
    const logicAppEvents = [];

    const logicAppUrl = process.env.S17_LOGICAPP_URL;

    for (let i = 0; i < eventHubMessages.length; i++) {

        let data = eventHubMessages[i];

        if (typeof data === 'string') {
            try {
                data = JSON.parse(data);
            } catch (err) {
                context.log.error('Invalid JSON skipped:', data);
                continue;
            }
        }

        const props =
            (context.bindingData.systemPropertiesArray || [])[i] || {};

        const deviceId =
            props['iothub-connection-device-id'] ||
            data.deviceId ||
            'unknown';

        const receivedAt = new Date().toISOString();

        // Preserve existing project functionality
        const doc = {
            id: `${context.invocationId}-${i}`,
            deviceId: deviceId,
            temperature: data.temperature,
            humidity: data.humidity,
            highTemp: Number(data.temperature) > 30,
            receivedAt: receivedAt
        };

        // S17 Cheese Aging Cave processing
        if (
            data.scenario === 'S17' &&
            deviceId === 's17-2026512812'
        ) {

            const T = Number(data.temperature);
            const RH = Number(data.humidity);

            if (
                !Number.isFinite(T) ||
                !Number.isFinite(RH) ||
                RH < 0 ||
                RH > 100 ||
                T === -237.3
            ) {
                context.log.error('Invalid S17 telemetry:', data);
                continue;
            }

            // Saturation vapor pressure
            const svp =
                0.6108 * Math.exp((17.27 * T) / (T + 237.3));

            // Vapor Pressure Deficit
            const vpd = Number(
                (svp * (1 - RH / 100)).toFixed(2)
            );

            // VPD status classification
            let vpdStatus;

            if (vpd < 0.05) {
                vpdStatus = 'SATURATED';
            } else if (vpd < 0.25) {
                vpdStatus = 'AGING OK';
            } else {
                vpdStatus = 'TOO DRY';
            }

            // Add S17 fields to Cosmos DB document
            doc.scenario = 'S17';
            doc.vpd = vpd;
            doc.vpdStatus = vpdStatus;

            // Prepare enriched Event Grid-compatible event
            // Send email only when humidity is below 80%
            if (RH < 80 && logicAppUrl) {

                const event = {
                    id: `${context.invocationId}-${i}-s17`,
                    topic: 's17-processed-telemetry',
                    subject: `devices/${deviceId}`,
                    eventType: 'Microsoft.Devices.DeviceTelemetry',
                    eventTime: receivedAt,

                    data: {
                        body: {
                            deviceId: deviceId,
                            scenario: 'S17',
                            temperature: T,
                            humidity: RH,
                            vpd: vpd,
                            vpdStatus: vpdStatus
                        },
                        properties: {},
                        systemProperties: {
                            'iothub-connection-device-id': deviceId,
                            'iothub-message-source': 'Telemetry'
                        }
                    },

                    dataVersion: '1.0',
                    metadataVersion: '1'
                };

                logicAppEvents.push(event);
            }
        }

        docs.push(doc);
    }

    // Preserve existing Cosmos DB output
    context.bindings.outputDocuments = docs;

    // Preserve existing SignalR dashboard
    context.bindings.signalRMessages = docs.map(doc => {

        const reading = {
            deviceId: doc.deviceId,
            temperature: doc.temperature,
            humidity: doc.humidity,
            highTemp: doc.highTemp,
            receivedAt: doc.receivedAt
        };

        if (doc.scenario !== undefined) {
            reading.scenario = doc.scenario;
        }

        if (doc.vpd !== undefined) {
            reading.vpd = doc.vpd;
            reading.vpdStatus = doc.vpdStatus;
        }

        return {
            target: 'newReading',
            arguments: [reading]
        };
    });

    // Send enriched S17 telemetry to the new Logic App
    if (logicAppEvents.length > 0) {

        if (!logicAppUrl) {
            context.log.error('S17_LOGICAPP_URL is missing.');
        } else {
            try {
                for (const event of logicAppEvents) {
                    const status = await sendToS17LogicApp(
                        logicAppUrl,
                        event
                    );

                    context.log(
                        `S17 Logic App delivery succeeded: HTTP ${status}`
                    );
                }
            } catch (err) {
                context.log.error(
                    'S17 Logic App delivery failed:',
                    err.message
                );
            }
        }
    }

    context.log(
        `Saved and broadcast ${docs.length} readings. ` +
        `S17 Logic App events: ${logicAppEvents.length}`
    );
};
