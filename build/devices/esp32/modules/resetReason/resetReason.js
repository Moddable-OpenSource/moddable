const reasons = Object.freeze([
    "Unknown",
    "Power-On",
    "External Pin",
    "Software",
    "Panic",
    "Interrupt WDT",
    "Task WDT",
    "Other WDT",
    "Deep Sleep",
    "Brownout",
    "SDIO"
]);

function _reset_reason() { return native("xs_esp32_reset_reason").call(this); }

export default function getResetReason() {
    const reason = _reset_reason();
    return {reason, string: reasons[reason] ?? "Invalid"};
}
