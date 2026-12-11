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

export const getBroadcast = (params) => {
  return service({
    url: '/broadcast/list',
    method: 'get',
    params
  })
}

export const exportBroadcast = (tableData, fileName) => {
  service({
    url: '/broadcast/export',
    method: 'post',
    data: {
      fileName: fileName,
      infoList: tableData
    },
    responseType: 'blob'
  }).then((res) => {
    handleFileError(res, fileName)
  })
}

export const exportAllBroadcast = (data) => {
  return service({
    url: '/broadcast/exportAll',
    method: 'post',
    data,
    responseType: 'blob',
  }).then((res) => {
    handleFileError(res, data.fileName)
  })
}

export const deleteBroadcast = (data) => {
  return service({
    url: '/broadcast/delete',
    method: 'delete',
    data
  })
}
