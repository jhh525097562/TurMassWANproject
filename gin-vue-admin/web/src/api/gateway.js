import service from '@/utils/request'
import { ElMessage } from 'element-plus'

const handleFileError = (res, fileName) => {
  if (typeof (res.data) !== 'undefined') {
    if (res.data.type === 'application/json') {
      const reader = new FileReader()
      reader.onload = function() {
        const message = JSON.parse(reader.result).msg
        ElMessage({
          showClose: true,
          message: message,
          type: 'error'
        })
      }
      reader.readAsText(new Blob([res.data]))
    }
  } else {
    var downloadUrl = window.URL.createObjectURL(new Blob([res]))
    var a = document.createElement('a')
    a.style.display = 'none'
    a.href = downloadUrl
    a.download = fileName
    var event = new MouseEvent('click')
    a.dispatchEvent(event)
  }
}

export const addGateway = (data) => {
  return service({
    url: '/gateway/add',
    method: 'post',
    data
  })
}

export const deleteGateway = (data) => {
  return service({
    url: '/gateway/delete',
    method: 'delete',
    data
  })
}

export const updateGateway = (data) => {
  return service({
    url: '/gateway/update',
    method: 'put',
    data
  })
}

export const getGateway = (params) => {
  return service({
    url: '/gateway/list',
    method: 'get',
    params
  })
}

export const getGatewayById = (params) => {
  return service({
    url: '/gateway/get',
    method: 'get',
    params
  })
}

export const downlinkGateway = (data) => {
  return service({
    url: '/gateway/downlink',
    method: 'post',
    data
  })
}

export const configGateway = (data) => {
  return service({
    url: '/gateway/config',
    method: 'post',
    data
  })
}

export const exportGateway = (fileName, devType, tableData) => {
  service({
    url: '/gateway/export',
    method: 'post',
    data: {
      fileName: fileName,
      devType: devType,
      infoList: tableData
    },
    responseType: 'blob'
  }).then((res) => {
    handleFileError(res, fileName)
  })
}

export const templateGateway = (fileName, devType) => {
  service({
    url: '/gateway/template',
    method: 'get',
    params: {
      fileName: fileName,
      devType: devType
    },
    responseType: 'blob'
  }).then((res) => {
    handleFileError(res, fileName)
  })
}
