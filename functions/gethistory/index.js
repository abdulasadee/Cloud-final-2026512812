
module.exports = async function (context, req) {
    const readings = context.bindings.readings || [];

    const from = req.query.from
        ? new Date(req.query.from)
        : new Date(Date.now() - 24 * 60 * 60 * 1000);

    const to = req.query.to
        ? new Date(req.query.to)
        : new Date();

    if (isNaN(from.getTime()) || isNaN(to.getTime()) || from > to) {
        context.res = {
            status: 400,
            body: { error: "Invalid date range. Use from and to." }
        };
        return;
    }

    const history = readings
        .filter(r => {
            const date = new Date(r.receivedAt);
            return date >= from && date <= to;
        })
        .sort((a, b) =>
            new Date(a.receivedAt) - new Date(b.receivedAt)
        );

    context.res = {
        status: 200,
        headers: { "Content-Type": "application/json" },
        body: {
            count: history.length,
            from: from.toISOString(),
            to: to.toISOString(),
            readings: history
        }
    };
};
