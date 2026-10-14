const camerasAguardando = {}

exports.ativarCamera = (req, res) => {
  const idSetor = req.query.setor || req.body.id_setor || 1

  console.log(`[NFC] Cartão lido! Ativando câmera do setor ${idSetor}...`)

  const fila = camerasAguardando[idSetor]

  if (fila && fila.length > 0) {
    while (fila.length > 0) {
      const clienteRes = fila.shift()
      clienteRes.json({ ativar: true, setor: idSetor })
    }
    return res.status(200).json({ status: 'sucesso', mensagem: `Câmera do setor ${idSetor} acionada com sucesso!` })
  }

  return res.status(200).json({ status: 'pendente', mensagem: `Comando registrado para o setor ${idSetor}.` })
}

exports.aguardarAtivacao = (req, res) => {
  const idSetor = req.query.setor || 1

  if (!camerasAguardando[idSetor]) {
    camerasAguardando[idSetor] = []
  }

  camerasAguardando[idSetor].push(res)

  req.on('close', () => {
    if (camerasAguardando[idSetor]) {
      camerasAguardando[idSetor] = camerasAguardando[idSetor].filter((r) => r !== res)
    }
  })

  setTimeout(() => {
    if (camerasAguardando[idSetor] && camerasAguardando[idSetor].includes(res)) {
      camerasAguardando[idSetor] = camerasAguardando[idSetor].filter((r) => r !== res)
      if (!res.headersSent) {
        res.status(200).json({ ativar: false })
      }
    }
  }, 25000)
}
