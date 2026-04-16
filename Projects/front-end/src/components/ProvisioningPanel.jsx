import { useState } from 'react'
import { useWebSerial } from '../hooks/useWebSerial'

/* ── Stepper ─────────────────────────────────────────── */
function Stepper({ current }) {
  const steps = ['Conectar cabo', 'Configurar Wi-Fi', 'Pronto']
  return (
    <div className="prov-stepper">
      {steps.map((label, i) => (
        <div key={i} className="prov-stepper-item">
          <div className={`prov-stepper-dot ${
            i < current ? 'done' : i === current ? 'active' : 'pending'
          }`}>
            {i < current ? <CheckIcon /> : i + 1}
          </div>
          <span className={`prov-stepper-label ${i === current ? 'active' : ''}`}>
            {label}
          </span>
          {i < steps.length - 1 && (
            <div className={`prov-stepper-line ${i < current ? 'done' : ''}`} />
          )}
        </div>
      ))}
    </div>
  )
}

/* ── Icons ───────────────────────────────────────────── */
function CheckIcon() {
  return (
    <svg width="12" height="12" viewBox="0 0 24 24" fill="none"
      stroke="currentColor" strokeWidth="3" strokeLinecap="round" strokeLinejoin="round">
      <polyline points="20 6 9 17 4 12" />
    </svg>
  )
}

function UsbIcon() {
  return (
    <svg width="30" height="30" viewBox="0 0 24 24" fill="none"
      stroke="currentColor" strokeWidth="1.5" strokeLinecap="round" strokeLinejoin="round">
      <path d="M12 2v12" />
      <path d="M9 5l3-3 3 3" />
      <path d="M9 10h6" />
      <circle cx="8" cy="16" r="2" />
      <circle cx="16" cy="16" r="2" />
      <path d="M8 18v2a2 2 0 0 0 2 2h4a2 2 0 0 0 2-2v-2" />
    </svg>
  )
}

function WifiIcon() {
  return (
    <svg width="30" height="30" viewBox="0 0 24 24" fill="none"
      stroke="currentColor" strokeWidth="1.5" strokeLinecap="round" strokeLinejoin="round">
      <path d="M5 12.55a11 11 0 0 1 14.08 0" />
      <path d="M1.42 9a16 16 0 0 1 21.16 0" />
      <path d="M8.53 16.11a6 6 0 0 1 6.95 0" />
      <circle cx="12" cy="20" r="1" fill="currentColor" />
    </svg>
  )
}

function SuccessIcon() {
  return (
    <svg width="30" height="30" viewBox="0 0 24 24" fill="none"
      stroke="currentColor" strokeWidth="1.5" strokeLinecap="round" strokeLinejoin="round">
      <path d="M22 11.08V12a10 10 0 1 1-5.93-9.14" />
      <polyline points="22 4 12 14.01 9 11.01" />
    </svg>
  )
}

function EyeIcon({ open }) {
  return open ? (
    <svg width="15" height="15" viewBox="0 0 24 24" fill="none"
      stroke="currentColor" strokeWidth="2" strokeLinecap="round" strokeLinejoin="round">
      <path d="M1 12s4-8 11-8 11 8 11 8-4 8-11 8-11-8-11-8z" />
      <circle cx="12" cy="12" r="3" />
    </svg>
  ) : (
    <svg width="15" height="15" viewBox="0 0 24 24" fill="none"
      stroke="currentColor" strokeWidth="2" strokeLinecap="round" strokeLinejoin="round">
      <path d="M17.94 17.94A10.07 10.07 0 0 1 12 20c-7 0-11-8-11-8a18.45 18.45 0 0 1 5.06-5.94" />
      <path d="M9.9 4.24A9.12 9.12 0 0 1 12 4c7 0 11 8 11 8a18.5 18.5 0 0 1-2.16 3.19" />
      <line x1="1" y1="1" x2="23" y2="23" />
    </svg>
  )
}

/* ── Unsupported browser ─────────────────────────────── */
function UnsupportedBanner() {
  return (
    <div className="connect-view">
      <div className="connect-hero">
        <div className="connect-hero-icon" style={{ background: '#FEF3C7', color: '#D97706' }}>
          <svg width="28" height="28" viewBox="0 0 24 24" fill="none"
            stroke="currentColor" strokeWidth="1.5" strokeLinecap="round" strokeLinejoin="round">
            <path d="M10.29 3.86L1.82 18a2 2 0 0 0 1.71 3h16.94a2 2 0 0 0 1.71-3L13.71 3.86a2 2 0 0 0-3.42 0z" />
            <line x1="12" y1="9" x2="12" y2="13" />
            <line x1="12" y1="17" x2="12.01" y2="17" />
          </svg>
        </div>
        <h2>Navegador não suportado</h2>
        <p>
          A configuração via USB requer a <strong>Web Serial API</strong>, disponível no
          Google Chrome e Microsoft Edge (versão 89+).
        </p>
      </div>
      <div className="connection-card" style={{ maxWidth: 380 }}>
        <p style={{ fontSize: '0.8125rem', color: 'var(--text-2)', lineHeight: 1.6 }}>
          Abra esta página no <strong>Chrome</strong> ou <strong>Edge</strong> para usar
          a configuração automática via cabo USB.
        </p>
      </div>
    </div>
  )
}

/* ── Panel principal ─────────────────────────────────── */
export function ProvisioningPanel({ onProvisioned }) {
  const [ssid, setSsid]             = useState('')
  const [password, setPassword]     = useState('')
  const [showPassword, setShowPass] = useState(false)

  const { phase, firmware, ip, error, supported, connect, configureWifi, reset } = useWebSerial()

  if (!supported) return <UnsupportedBanner />

  const stepIndex = { idle: 0, requesting: 0, handshake: 0, error: 0, ready: 1, configuring: 1, success: 2 }[phase] ?? 0

  function handleWifiSubmit(e) {
    e.preventDefault()
    if (ssid.trim()) configureWifi(ssid.trim(), password)
  }

  function handleConnectWebSocket() {
    reset()
    onProvisioned(ip)
  }

  /* ── Step 1: conectar cabo ── */
  const isStep1 = ['idle', 'requesting', 'handshake', 'error'].includes(phase)
  /* ── Step 2: configurar Wi-Fi ── */
  const isStep2 = ['ready', 'configuring'].includes(phase)
  /* ── Step 3: sucesso ── */
  const isStep3 = phase === 'success'

  return (
    <div className="connect-view" style={{ gap: '1.5rem' }}>
      <Stepper current={stepIndex} />

      {/* ─ Step 1 ─ */}
      {isStep1 && (
        <>
          <div className="connect-hero">
            <div className="connect-hero-icon">
              <UsbIcon />
            </div>
            <h2>Conecte o ESP32 via USB</h2>
            <p>
              Conecte o ESP32 ao computador com um cabo USB. O navegador irá
              solicitar permissão para acessar a porta serial.
            </p>
          </div>

          <div className="connection-card" style={{ gap: '0.875rem' }}>
            <ol className="prov-instructions">
              <li>Ligue o ESP32 e conecte o cabo USB ao computador</li>
              <li>Clique em <strong>Detectar dispositivo</strong> abaixo</li>
              <li>Selecione a porta COM correspondente ao ESP32</li>
            </ol>

            <button
              onClick={connect}
              disabled={phase === 'requesting' || phase === 'handshake'}
              style={{ width: '100%' }}
            >
              {phase === 'requesting' ? 'Aguardando seleção…'
               : phase === 'handshake' ? <span style={{ display:'flex', alignItems:'center', justifyContent:'center', gap:8 }}><span className="spinner" /> Aguardando boot do ESP32…</span>
               : 'Detectar dispositivo'}
            </button>

            {error && (
              <div className="prov-error-box">
                <strong>Erro:</strong> {error}
              </div>
            )}

            <p className="connect-tip" style={{ margin: 0 }}>
              <span className="connect-tip-icon">
                <svg width="14" height="14" viewBox="0 0 24 24" fill="none"
                  stroke="currentColor" strokeWidth="2" strokeLinecap="round" strokeLinejoin="round">
                  <circle cx="12" cy="12" r="10" /><path d="M12 16v-4M12 8h.01" />
                </svg>
              </span>
              O firmware do ESP32 precisa ter suporte ao protocolo de provisionamento serial.
            </p>
          </div>
        </>
      )}

      {/* ─ Step 2 ─ */}
      {isStep2 && (
        <>
          <div className="connect-hero">
            <div className="connect-hero-icon">
              <WifiIcon />
            </div>
            <h2>Configure a rede Wi-Fi</h2>
            <p>
              Dispositivo detectado{firmware ? ` — Firmware ${firmware}` : ''}. Informe as credenciais
              da rede Wi-Fi à qual o ESP32 deve se conectar.
            </p>
          </div>

          <form onSubmit={handleWifiSubmit} className="connection-card" style={{ gap: '1rem' }}>
            <div>
              <label className="field-label">Nome da rede (SSID)</label>
              <input
                className="prov-input"
                type="text"
                placeholder="MinhaRede"
                value={ssid}
                onChange={e => setSsid(e.target.value)}
                disabled={phase === 'configuring'}
                autoComplete="off"
                spellCheck={false}
              />
            </div>

            <div>
              <label className="field-label">Senha</label>
              <div className="prov-password-wrap">
                <input
                  className="prov-input"
                  type={showPassword ? 'text' : 'password'}
                  placeholder="••••••••"
                  value={password}
                  onChange={e => setPassword(e.target.value)}
                  disabled={phase === 'configuring'}
                  autoComplete="new-password"
                />
                <button
                  type="button"
                  className="prov-eye-btn"
                  onClick={() => setShowPass(v => !v)}
                  tabIndex={-1}
                >
                  <EyeIcon open={showPassword} />
                </button>
              </div>
            </div>

            {error && (
              <div className="prov-error-box">
                <strong>Erro:</strong> {error}
              </div>
            )}

            <div style={{ display: 'flex', gap: '0.5rem' }}>
              <button
                type="button"
                className="btn-outline"
                style={{ width: 'auto', flexShrink: 0 }}
                onClick={reset}
                disabled={phase === 'configuring'}
              >
                Voltar
              </button>
              <button
                type="submit"
                style={{ flex: 1 }}
                disabled={phase === 'configuring' || !ssid.trim()}
              >
                {phase === 'configuring'
                  ? <span style={{ display:'flex', alignItems:'center', justifyContent:'center', gap:8 }}>
                      <span className="spinner" /> Conectando ao Wi-Fi…
                    </span>
                  : 'Configurar Wi-Fi'}
              </button>
            </div>

            {phase === 'configuring' && (
              <p style={{ fontSize: '0.75rem', color: 'var(--text-3)', textAlign: 'center' }}>
                Aguarde — pode levar até 30 segundos…
              </p>
            )}
          </form>
        </>
      )}

      {/* ─ Step 3: sucesso ─ */}
      {isStep3 && (
        <>
          <div className="connect-hero">
            <div className="connect-hero-icon" style={{ background: '#DCFCE7', color: '#16A34A' }}>
              <SuccessIcon />
            </div>
            <h2>Wi-Fi configurado com sucesso</h2>
            <p>O ESP32 está conectado à rede. Anote o IP abaixo — você pode desconectar o cabo USB.</p>
          </div>

          <div className="connection-card" style={{ alignItems: 'center', textAlign: 'center', gap: '1.25rem' }}>
            <div>
              <p className="field-label" style={{ marginBottom: '0.5rem' }}>Endereço IP do ESP32</p>
              <span className="prov-ip-display">{ip}</span>
            </div>

            <button onClick={handleConnectWebSocket} style={{ width: '100%' }}>
              Conectar via WebSocket →
            </button>

            <button
              type="button"
              className="btn-outline"
              style={{ width: '100%' }}
              onClick={reset}
            >
              Configurar outro dispositivo
            </button>
          </div>
        </>
      )}
    </div>
  )
}
