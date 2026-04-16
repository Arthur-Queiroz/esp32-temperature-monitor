import { useTemperatureHistory } from '../hooks/useTemperatureHistory'

function formatDate(iso) {
  const d = new Date(iso)
  return d.toLocaleString('pt-BR', {
    day: '2-digit', month: '2-digit', year: '2-digit',
    hour: '2-digit', minute: '2-digit', second: '2-digit',
  })
}

export function TemperatureHistory() {
  const { records, loading, error } = useTemperatureHistory()

  return (
    <div className="history-panel">
      <div className="history-header">
        <span className="sensor-label">Histórico de temperatura</span>
        {loading && <span className="sensor-label">…</span>}
      </div>

      {error && <p className="history-error">Erro ao carregar: {error}</p>}

      {!error && records.length === 0 && !loading && (
        <p className="history-empty">Nenhum registro ainda.</p>
      )}

      {records.length > 0 && (
        <div className="history-table-wrap">
          <table className="history-table">
            <thead>
              <tr>
                <th>Data / Hora</th>
                <th>Placa</th>
                <th>Temp.</th>
              </tr>
            </thead>
            <tbody>
              {records.map((r) => (
                <tr key={r.id}>
                  <td>{formatDate(r.createdAt)}</td>
                  <td>{r.boardId}</td>
                  <td className="temp-cell">{r.value.toFixed(1)} °C</td>
                </tr>
              ))}
            </tbody>
          </table>
        </div>
      )}
    </div>
  )
}
