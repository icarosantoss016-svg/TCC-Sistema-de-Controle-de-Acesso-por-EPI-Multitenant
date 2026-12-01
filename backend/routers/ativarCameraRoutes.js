const express = require('express')
const router = express.Router()
const ativarCameraController = require('../controllers/ativarCameraController')

router.all('/api/ativar-camera', ativarCameraController.ativarCamera)

router.get('/api/aguardar-ativacao', ativarCameraController.aguardarAtivacao)

module.exports = router
