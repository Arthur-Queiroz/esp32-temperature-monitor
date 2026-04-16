import { useState, useRef, useCallback } from 'react'

/**
 * Protocolo serial (JSON + newline, 115200 baud):
 *
 * Cliente → ESP32:
 *   {"cmd":"ping"}
 *   {"cmd":"wifi","ssid":"MinhaRede","pass":"minhasenha"}
 *
 * ESP32 → Cliente:
 *   {"status":"ready","firmware":"1.0.0"}
 *   {"status":"connecting"}
 *   {"status":"connected","ip":"192.168.1.42"}
 *   {"status":"error","message":"Senha incorreta"}
 */

export function useWebSerial() {
  const [phase, setPhase] = useState('idle')
  // idle | requesting | handshake | ready | configuring | success | error
  const [firmware, setFirmware] = useState(null)
  const [ip, setIp]             = useState(null)
  const [error, setError]       = useState(null)

  const portRef   = useRef(null)
  const readerRef = useRef(null)
  const writerRef = useRef(null)
  const bufRef    = useRef('')
  const queueRef  = useRef([]) // resolvers pendentes de readLine

  const supported = 'serial' in navigator

  /* ── Leitura por linha ─────────────────────────────── */
  function _processBuffer() {
    let idx
    while ((idx = bufRef.current.indexOf('\n')) !== -1) {
      const line = bufRef.current.slice(0, idx).trim()
      bufRef.current = bufRef.current.slice(idx + 1)
      // Ignora linhas que não são JSON (ex: debug serial do firmware)
      if (line.startsWith('{') && queueRef.current.length > 0) {
        queueRef.current.shift()(line)
      }
    }
  }

  function _readLine(timeoutMs = 8000) {
    return new Promise((resolve, reject) => {
      const tid = setTimeout(() => {
        const idx = queueRef.current.findIndex(r => r === resolve)
        if (idx !== -1) queueRef.current.splice(idx, 1)
        reject(new Error('Sem resposta do firmware — verifique se o firmware correto está instalado'))
      }, timeoutMs)

      queueRef.current.push((line) => {
        clearTimeout(tid)
        resolve(line)
      })
      _processBuffer()
    })
  }

  async function _startReading(port) {
    const decoder = new TextDecoder()
    readerRef.current = port.readable.getReader()
    try {
      while (true) {
        const { value, done } = await readerRef.current.read()
        if (done) break
        bufRef.current += decoder.decode(value, { stream: true })
        _processBuffer()
      }
    } catch {
      // porta fechada normalmente
    }
  }

  async function _writeLine(text) {
    await writerRef.current.write(new TextEncoder().encode(text + '\n'))
  }

  async function _cleanup() {
    queueRef.current = []
    bufRef.current   = ''
    try { readerRef.current?.cancel() }     catch {}
    try { readerRef.current?.releaseLock() } catch {}
    try { writerRef.current?.releaseLock() } catch {}
    try { await portRef.current?.close() }  catch {}
    portRef.current  = null
    readerRef.current = null
    writerRef.current = null
  }

  /* ── Detectar dispositivo ──────────────────────────── */
  const connect = useCallback(async () => {
    if (!supported) return
    setError(null)
    setPhase('requesting')

    try {
      const port = await navigator.serial.requestPort()
      await port.open({ baudRate: 115200 })
      portRef.current  = port
      writerRef.current = port.writable.getWriter()

      setPhase('handshake')
      _startReading(port) // loop de leitura em background

      // Abre a porta serial → ESP32 recebe sinal DTR → auto-reset.
      // Aguarda o boot terminar antes de enviar o ping (~2 s típico).
      await new Promise(resolve => setTimeout(resolve, 2500))

      await _writeLine('{"cmd":"ping"}')

      const raw = await _readLine(8000)
      const msg = JSON.parse(raw)

      if (msg.status !== 'ready') throw new Error('Firmware não reconhecido')

      setFirmware(msg.firmware ?? null)
      setPhase('ready')

    } catch (err) {
      if (err.name === 'NotFoundError') {
        // usuário cancelou o seletor de porta
        setPhase('idle')
        return
      }
      setPhase('error')
      setError(err.message)
      await _cleanup()
    }
  }, [supported])

  /* ── Enviar credenciais Wi-Fi ──────────────────────── */
  const configureWifi = useCallback(async (ssid, password) => {
    setError(null)
    setPhase('configuring')

    try {
      await _writeLine(JSON.stringify({ cmd: 'wifi', ssid, pass: password }))

      // Aguarda até 30 s: pode receber vários {"status":"connecting"} antes do final
      const deadline = Date.now() + 30_000
      while (Date.now() < deadline) {
        const remaining = deadline - Date.now()
        const raw = await _readLine(remaining)
        const msg = JSON.parse(raw)

        if (msg.status === 'connected') {
          setIp(msg.ip)
          setPhase('success')
          return msg.ip
        }
        if (msg.status === 'error') {
          throw new Error(msg.message ?? 'Falha ao conectar ao Wi-Fi')
        }
        // status === 'connecting' → continua aguardando
      }
      throw new Error('Tempo esgotado aguardando a conexão Wi-Fi')

    } catch (err) {
      setPhase('error')
      setError(err.message)
    }
  }, [])

  /* ── Desconectar porta serial ──────────────────────── */
  const reset = useCallback(async () => {
    await _cleanup()
    setPhase('idle')
    setIp(null)
    setFirmware(null)
    setError(null)
  }, [])

  return { phase, firmware, ip, error, supported, connect, configureWifi, reset }
}
