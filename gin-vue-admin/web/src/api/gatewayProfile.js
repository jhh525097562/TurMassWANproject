import service from '@/utils/request'

export const addGatewayProfile = (data) => {
  return service({
    url: '/gateway_profile/add',
    method: 'post',
    data
  })
}

export const deleteGatewayProfile = (data) => {
  return service({
    url: '/gateway_profile/delete',
    method: 'delete',
    data
  })
}

export const updateGatewayProfile = (data) => {
  return service({
    url: '/gateway_profile/update',
    method: 'put',
    data
  })
}

export const getGatewayProfile = (params) => {
  return service({
    url: '/gateway_profile/list',
    method: 'get',
    params
  })
}

export const getGatewayProfileById = (params) => {
  return service({
    url: '/gateway_profile/get',
    method: 'get',
    params
  })
}
