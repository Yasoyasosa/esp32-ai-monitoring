const { createClient } = require("@supabase/supabase-js");

const supabase = createClient(
    process.env.SUPABASE_URL,
    process.env.SUPABASE_SECRET_KEY
);

module.exports = async (req, res) => {
    try {
        // Mengambil data sensor terbaru
        const { data: sensors, error: sensorError } =
            await supabase
                .from("sensor_data")
                .select("*")
                .order("created_at", { ascending: false })
                .limit(20);

        if (sensorError) throw sensorError;

        // Mengambil evaluasi model terbaru
        const { data: metrics, error: metricsError } =
            await supabase
                .from("model_metrics")
                .select("*")
                .order("trained_at", { ascending: false })
                .limit(1);

        if (metricsError) throw metricsError;

        res.status(200).json({
            success: true,
            sensors: sensors,
            metrics: metrics[0] || null
        });

    } catch (error) {
        res.status(500).json({
            success: false,
            message: error.message
        });
    }
};