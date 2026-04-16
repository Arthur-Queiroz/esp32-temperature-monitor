export function SensorDisplay({ sensor, data, connected }) {
  const isTemp     = sensor === 'temperature'
  const value      = isTemp ? data.temperature : data.pressure
  const unit       = isTemp ? '°C' : 'kPa'
  const label      = isTemp ? 'Temperatura' : 'Pressão'

  function formatValue() {
    if (!connected)      return '—'
    if (value === null)  return 'ERRO'
    return isTemp ? value.toFixed(1) : value.toFixed(2)
  }

  const formatted = formatValue()
  const showUnit  = value !== null && connected

  return (
    <div className="sensor-display">
      <p className="sensor-label">{label}</p>
      <p className="sensor-value">
        {formatted === '—'
          ? <span className="sensor-value-dash">—</span>
          : formatted
        }
        {showUnit && <span className="sensor-unit"> {unit}</span>}
      </p>
    </div>
  )
}
