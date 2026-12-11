<template>
  <div>
    <div class="gva-search-box">
      <el-form ref="searchForm" :inline="true" :model="searchInfo">
        <el-form-item label="设备EUI">
          <el-input v-model="searchInfo.dev_eui" maxlength="16" style="width:180px" />
        </el-form-item>
        <el-form-item label="终端描述">
          <el-input v-model="searchInfo.description" maxlength="64" style="width:180px" />
        </el-form-item>
        <el-form-item>
          <el-button type="primary" icon="search" @click="onSubmit">查询</el-button>
          <el-button icon="refresh" @click="onReset">重置</el-button>
        </el-form-item>
      </el-form>
    </div>
    <div class="gva-table-box">
      <div class="gva-btn-list">
        <el-button type="primary" icon="plus" :disabled="addForm.user_id===1" @click="openDialog('add')">新增</el-button>
        <el-button icon="delete" :disabled="!terminals.length" style="margin-left: 10px;" @click="onDelete()">删除</el-button>
        <el-button type="primary" icon="upload" style="margin-left: 10px;" :disabled="addForm.user_id===1" @click="exportFunc('终端信息.xlsx')">导出</el-button>
        <el-upload :action="`/terminal/import?dev_type=1&user_id=`+addForm.user_id" :headers="{'x-token':userStore.token}" :on-error="uploadFunc" :on-success="uploadFunc" :show-file-list="false">
          <el-button type="primary" icon="download" style="margin-left: 10px;" :disabled="addForm.user_id===1">导入</el-button>
        </el-upload>
        <el-button type="success" icon="upload" style="margin-left: 10px;" :disabled="addForm.user_id===1" @click="templateFunc('终端导入模板.xlsx')">下载导入模板</el-button>
        <el-select v-model="addForm.user_id" placeholder="请选择" style="margin-left: 10px; width:180px" @change="loadTerminalForm" v-if="userStore.userInfo.ID===1">
          <el-option
            v-for="item in user_options "
            :key="item.ID"
            :label="`${item.userName}`"
            :value="item.ID"
          />
        </el-select>
      </div>
      <el-table :data="tableData" :style="{'max-height': '1182px'}" style="overflow-y:auto;" @sort-change="sortChange" @selection-change="handleSelectionChange">
        <el-table-column type="selection" width="40" fixed="left" />
        <el-table-column align="left" label="设备EUI" min-width="180" prop="dev_eui" sortable="custom" :show-overflow-tooltip='true' fixed="left">
          <template #default="scope" v-if="userStore.userInfo.ID!==1">
            <div @click="listUplinkFunc(scope.row)">
              <text style="text-decoration: underline; color: blue">{{scope.row.dev_eui}}</text>
            </div>
          </template>
        </el-table-column>
        <el-table-column align="left" label="设备模式" min-width="110" prop="dev_mode" sortable="custom" :show-overflow-tooltip='true' />
        <el-table-column align="left" label="网关ID" min-width="180" prop="gw_id" :show-overflow-tooltip='true' />
        <el-table-column align="left" label="TDD序号" min-width="100" prop="up_slot_idx" :show-overflow-tooltip='true' />
        <el-table-column align="left" label="速率序号" min-width="80" prop="rate_idx" :show-overflow-tooltip='true' />
        <el-table-column align="left" label="RSSI" min-width="60" prop="rssi" :show-overflow-tooltip='true' />
        <el-table-column align="left" label="SNR" min-width="60" prop="snr" :show-overflow-tooltip='true' />
        <el-table-column align="left" label="上行测试丢包率" min-width="200" prop="loss_rate" :show-overflow-tooltip='true'>
        <template #default="scope">
            <div @click="showLossInfoFunc(scope.row)">
              <text style="text-decoration: underline; color: blue">{{scope.row.loss_rate}}</text>
            </div>
          </template>
        </el-table-column>
        <el-table-column align="left" label="最近时间" min-width="160" prop="last_data_time" :show-overflow-tooltip='true' />
        <el-table-column align="left" label="最近数据" min-width="160" prop="last_data" :show-overflow-tooltip='true' />
        <el-table-column align="left" label="延时发送数据" min-width="160" prop="delay_data" :show-overflow-tooltip='true' />
        <el-table-column align="left" label="终端描述" min-width="120" prop="description" sortable="custom" :show-overflow-tooltip='true' />

        <el-table-column align="left" fixed="right" label="操作" width="310">
          <template #default="scope">
            <el-button icon="edit" type="primary" link @click="editFunc(scope.row)">编辑</el-button>
            <el-button icon="delete" type="primary" link @click="deleteFunc(scope.row)">删除</el-button>
            <el-button v-if="scope.row.downlink_len!=='0'" icon="bottom" type="primary" link @click="downlinkFunc(scope.row)">下行数据</el-button>
            <el-button v-if="scope.row.downlink_len==='0'" icon="bottom" type="info" link @click="downlinkFunc(scope.row)" :disabled="true">下行数据</el-button>
            <el-button v-if="scope.row.downlink_len!=='0'" icon="bottom" type="primary" link @click="releaseFunc(scope.row)">下线</el-button>
            <el-button v-if="scope.row.downlink_len==='0'" icon="bottom" type="info" link @click="releaseFunc(scope.row)" :disabled="true">下线</el-button>
          </template>
        </el-table-column>
      </el-table>
      <div class="gva-pagination">
        <el-pagination
          :current-page="page"
          :page-size="pageSize"
          :page-sizes="[10, 30, 50, 100, 300, 500, 1000]"
          :total="total"
          layout="total, sizes, prev, pager, next, jumper"
          @current-change="handleCurrentChange"
          @size-change="handleSizeChange"
        />
      </div>
    </div>
    <!-- 终端增改界面 -->
    <el-dialog v-model="addDialogForm" :before-close="closeAddDialog" :title="addDialogTitle">
      <el-form ref="addTerminalForm" :inline="true" :model="addForm" :rules="addRules" label-width="100px">
        <el-form-item label="设备EUI" prop="dev_eui" style="width:100%">
          <div style="display: flex; align-items: center; gap: 5px; width: 100%;">
            <el-input v-model="addForm.dev_eui" autocomplete="off" maxlength="16" :disabled="addForm.edit" />
            <el-button type="info" size="small" circle @click="showDevEuiTip">?</el-button>
          </div>
        </el-form-item>
        <el-form-item label="设备模式" prop="dev_mode" style="width:100%">
          <div style="display: flex; align-items: center; gap: 5px; width: 100%;">
            <el-select v-model="addForm.dev_mode" placeholder="请选择" style="width:100%">
              <el-option
                v-for="item in dev_mode_options"
                :key="item.value"
                :label="item.label"
                :value="item.value"
              />
            </el-select>
          </div>
        </el-form-item>
        <el-form-item label="网络ID" prop="nwk_id" style="width:100%" v-if="addForm.edit">
          <div style="display: flex; align-items: center; gap: 5px; width: 100%;">
            <el-input v-model="addForm.nwk_id" autocomplete="off" maxlength="2" :disabled="addForm.edit" />
            <el-button type="info" size="small" circle @click="showNwkIdTip">?</el-button>
          </div>
        </el-form-item>
        <el-form-item label="网络地址" prop="nwk_addr" style="width:100%" v-if="addForm.edit">
          <div style="display: flex; align-items: center; gap: 5px; width: 100%;">
            <el-input v-model="addForm.nwk_addr" autocomplete="off" maxlength="6" :disabled="addForm.edit" />
            <el-button type="info" size="small" circle @click="showNwkAddrTip">?</el-button>
          </div>
        </el-form-item>
        <el-form-item label="安全模式" prop="security_mode" style="width:100%">
          <div style="display: flex; align-items: center; gap: 5px; width: 100%;">
            <el-select v-model="addForm.security_mode" placeholder="请选择" style="width:100%">
              <el-option
                v-for="item in security_mode_options"
                :key="item.value"
                :label="item.label"
                :value="item.value"
              />
            </el-select>
          </div>
        </el-form-item>
        <el-form-item label="根密钥" prop="root_key" style="width:100%">
          <div style="display: flex; align-items: center; gap: 5px; width: 100%;">
            <el-input v-model="addForm.root_key" autocomplete="off" maxlength="32" />
            <el-button type="info" size="small" circle @click="showRootKeyTip">?</el-button>
          </div>
        </el-form-item>
        <el-form-item label="指定网关" prop="related_id" style="width:100%">
          <div style="display: flex; align-items: center; gap: 5px; width: 100%;">
            <el-input v-model="addForm.related_id" placeholder="不指定时无需填充" autocomplete="off" maxlength="16" />
            <el-button type="info" size="small" circle @click="showGwIdTip">?</el-button>
          </div>
        </el-form-item>
        <el-form-item label="终端描述" prop="description" style="width:100%">
          <div style="display: flex; align-items: center; gap: 5px; width: 100%;">
            <el-input v-model="addForm.description" autocomplete="off" maxlength="64" />
            <el-button type="info" size="small" circle @click="showDescriptionTip">?</el-button>
          </div>
        </el-form-item>
      </el-form>
      <template #footer>
        <div class="dialog-footer">
          <el-button @click="closeAddDialog">取 消</el-button>
          <el-button type="primary" @click="enterAddDialog">确 定</el-button>
        </div>
      </template>
    </el-dialog>
    <!-- 终端发送下行数据界面 -->
    <el-dialog v-model="downlinkDialogForm" :before-close="closeDownlinkDialog" :title='"发送下行数据"'>
      <el-form ref="downlinkTerminalForm" :model="downlinkForm" :rules="downlinkRules" label-width="100px">
        <el-form-item label="设备EUI" prop="dev_eui">
          <el-input v-model="downlinkForm.dev_eui" autocomplete="off" maxlength="16" :disabled="true" />
        </el-form-item>
        <!-- <el-form-item label="Port" prop="port">
          <div style="display: flex; align-items: center; gap: 5px; width: 100%;">
            <el-input v-model.number="downlinkForm.port" autocomplete="off" maxlength="3" />
            <el-button type="info" size="small" circle @click="showPortTip">?</el-button>
          </div>
        </el-form-item> -->
        <el-form-item label="下行数据" prop="data">
          <div style="display: flex; align-items: center; gap: 5px; width: 100%;">
            <el-input v-model="downlinkForm.data" autocomplete="off" maxlength="4096" />
            <el-button type="info" size="small" circle @click="showDataTip">?</el-button>
          </div>
        </el-form-item>
      </el-form>
      <template #footer>
        <div class="dialog-footer">
          <el-button @click="closeDownlinkDialog">取 消</el-button>
          <el-button type="primary" @click="enterDownlinkDialog">确 定</el-button>
        </div>
      </template>
    </el-dialog>  
    <!-- 终端查看上行消息界面 -->
    <el-dialog v-model="listUplinkDialogForm" :before-close="closeListUplinkDialog" :title='"终端消息"' width="75%">
      <el-select v-model="listUplinkFrameType" placeholder="请选择" style="margin-left: 10px; width:220px" @change="changeFrameType">
        <el-option
          v-for="item in frame_type_options "
          :key="item.value"
          :label="`${item.label}`"
          :value="item.value"
        />
      </el-select>
      <el-button type="primary" style="margin-left: 10px;" @click="toUplink">查看详情</el-button>
      <el-table :data="listUplinkTableData" :style="{'max-height': '582px'}" style="overflow-y:auto;" row-key="id">
        <el-table-column align="left" label="上行时间" min-width="80" prop="uplink_time" :show-overflow-tooltip='true' />
        <el-table-column align="left" label="设备EUI" min-width="80" prop="dev_eui" :show-overflow-tooltip='true' />
        <el-table-column align="left" label="网关ID" min-width="80" prop="gw_id" :show-overflow-tooltip='true' />
        <el-table-column align="left" label="RSSI" min-width="40" prop="rssi" :show-overflow-tooltip='true' />
        <el-table-column align="left" label="SNR" min-width="40" prop="snr" :show-overflow-tooltip='true' />
        <el-table-column align="left" label="Cnt" min-width="40" prop="cnt" :show-overflow-tooltip='true' />
        <!-- <el-table-column align="left" label="Port" min-width="40" prop="port" :show-overflow-tooltip='true' /> -->
        <el-table-column align="left" label="数据长度" min-width="40" prop="len" :show-overflow-tooltip='true' />
        <el-table-column align="left" label="上行数据" min-width="80" prop="data" :show-overflow-tooltip='true' />
      </el-table>
    </el-dialog>
    <!-- 终端查看下行消息界面 -->
    <el-dialog v-model="listDownlinkDialogForm" :before-close="closeListDownlinkDialog" :title='"终端消息"' width="75%">
      <el-select v-model="listDownlinkFrameType" placeholder="请选择" style="margin-left: 10px; width:220px" @change="changeFrameType">
        <el-option
          v-for="item in frame_type_options "
          :key="item.value"
          :label="`${item.label}`"
          :value="item.value"
        />
      </el-select>
      <el-button type="primary" style="margin-left: 10px;" @click="toDownlink">查看详情</el-button>
      <el-table :data="listDownlinkTableData" :style="{'max-height': '582px'}" style="overflow-y:auto;" row-key="id">
        <el-table-column align="left" label="下行时间" min-width="80" prop="downlink_time" :show-overflow-tooltip='true' />
        <el-table-column align="left" label="设备EUI" min-width="80" prop="dev_eui" :show-overflow-tooltip='true' />
        <el-table-column align="left" label="网关ID" min-width="80" prop="gw_id" :show-overflow-tooltip='true' />
        <el-table-column align="left" label="Cnt" min-width="40" prop="cnt" :show-overflow-tooltip='true' />
        <!-- <el-table-column align="left" label="Port" min-width="40" prop="port" :show-overflow-tooltip='true' /> -->
        <el-table-column align="left" label="数据长度" min-width="40" prop="len" :show-overflow-tooltip='true' />
        <el-table-column align="left" label="下行数据" min-width="80" prop="data" :show-overflow-tooltip='true' />
      </el-table>
    </el-dialog>
  </div>
</template>

<script>
export default {
  name: 'Terminal',
}
</script>

<script setup>
import {
  addTerminal,
  deleteTerminal,
  updateTerminal,
  getTerminal,
  getTerminalByEui,
  downlinkTerminal,
  exportTerminal,
  templateTerminal,
} from '@/api/terminal'
import { getUplink } from '@/api/uplink'
import { getDownlink } from '@/api/downlink'
import { getUserList } from '@/api/user'
import { useUserStore } from '@/pinia/modules/user'
import { toSQLLine } from '@/utils/stringFun'
import { ref } from 'vue'
import { ElMessage, ElMessageBox } from 'element-plus'
import router from '@/router'

const userStore = useUserStore()
const terminals = ref([])
const addForm = ref({
  dev_eui: '',
  dev_type: 1,
  dev_mode: 0,
  addr_mode: 0,
  nwk_id: '',
  nwk_addr: '',
  security_mode: 0,
  root_key: '00000000000000000000000000000000',
  related_id: '',
  description: '',
  user_id: userStore.userInfo.ID,
})
const dev_mode_options = ref([
  {
    label: 'CLASS A',
    value: 0
  },
  {
    label: 'CLASS C',
    value: 1
  },
])
const security_mode_options = ref([
  {
    label: '无',
    value: 0
  },
  {
    label: 'MIC校验',
    value: 1
  },
  {
    label: 'TEA加密',
    value: 2
  },
  {
    label: 'MIC校验+TEA加密',
    value: 3
  },
  {
    label: 'AES128加密',
    value: 4
  },
  {
    label: 'MIC校验+AES128加密',
    value: 5
  },
])
const user_options = ref([])

const type = ref('')
const addRules = ref({
  dev_eui: [{ required: true, message: '请输入设备EUI', trigger: 'blur' }],
  nwk_id: [{ required: true, message: '请输入网络ID', trigger: 'blur' }],
  nwk_addr: [{ required: true, message: '请输入网络地址', trigger: 'blur' }]
})

const downlinkForm = ref({
  dev_eui: '',
  dev_type: 1,
  dev_mode: '',
  addr_mode: '',
  nwk_id: '',
  nwk_addr: '',
  port: 0,
  data: '',
  user_id: userStore.userInfo.ID,
})
const downlinkRules = ref({
  port: [{ required: true, message: '请输入Port', trigger: 'blur' }],
  data: [{ required: true, message: '请输入下行数据', trigger: 'blur' }]
})

const page = ref(1)
const total = ref(0)
const pageSize = ref(10)
const tableData = ref([])
const searchInfo = ref({})

const onReset = () => {
  searchInfo.value = {}
  page.value = 1
  pageSize.value = 10
  getTableData()
}

// 搜索
const onSubmit = () => {
  page.value = 1
  getTableData()
}

// 分页
const handleSizeChange = (val) => {
  pageSize.value = val
  getTableData()
}

const handleCurrentChange = (val) => {
  page.value = val
  getTableData()
}

// 排序
const sortChange = ({ prop, order }) => {
  if (prop) {
    searchInfo.value.orderKey = toSQLLine(prop)
    searchInfo.value.desc = order === 'descending'
  }
  getTableData()
}

// 查询
const getTableData = async() => {
  const table = await getTerminal({ page: page.value, pageSize: pageSize.value, user_id: addForm.value.user_id, dev_type: 1, ...searchInfo.value })
  if (table.code === 0) {
    tableData.value = table.data.list
    total.value = table.data.total
    page.value = table.data.page
    pageSize.value = table.data.pageSize
  }

  if (userStore.userInfo.ID === 1) {
    const userTable = await getUserList({ page: 1, pageSize: 999 })
    if (userTable.code === 0) {
      user_options.value = userTable.data.list
    }
  }
}

getTableData()

// 批量操作
const handleSelectionChange = (val) => {
  terminals.value = val
}

const onDelete = async() => {
  ElMessageBox.confirm('确定要删除?', '提示', {
    confirmButtonText: '确定',
    cancelButtonText: '取消',
    type: 'warning'
  })
    .then(async() => {
      const dev_euis = terminals.value.map(item => item.dev_eui)
      const res = await deleteTerminal({ dev_euis: dev_euis, user_id: addForm.value.user_id })
      if (res.code === 0) {
        ElMessage({
          type: 'success',
          message: res.msg
        })
        if (tableData.value.length === dev_euis.length && page.value > 1) {
          page.value--
        }
        getTableData()
      }
    })
}

// 弹窗相关
const addTerminalForm = ref(null)
const initAddForm = () => {
  addForm.value.dev_eui = ''
  addForm.value.dev_type = 1
  addForm.value.dev_mode = 0
  addForm.value.addr_mode = 0
  addForm.value.nwk_id = ''
  addForm.value.nwk_addr = ''
  addForm.value.security_mode = 0
  addForm.value.root_key = '00000000000000000000000000000000'
  addForm.value.related_id = ''
  addForm.value.description = ''
  addForm.value.edit = false
}

const addDialogTitle = ref('新增终端')
const addDialogForm = ref(false)
const openDialog = (key) => {
  switch (key) {
    case 'add':
      addDialogTitle.value = '新增终端'
      break
    case 'edit':
      addForm.value.edit = 'true'
      addDialogTitle.value = '编辑终端'
      break
    default:
      break
  }
  type.value = key
  addDialogForm.value = true
}
const closeAddDialog = () => {
  initAddForm()
  addDialogForm.value = false
}

const editFunc = async(row) => {
  const res = await getTerminalByEui({ dev_eui: row.dev_eui, user_id: row.user_id })
  addForm.value = res.data
  openDialog('edit')
}

const enterAddDialog = async() => {
  addTerminalForm.value.validate(async valid => {
    if (valid) {
      switch (type.value) {
        case 'add':
          {
            const res = await addTerminal(addForm.value)
            if (res.code === 0) {
              ElMessage({
                type: 'success',
                message: '添加成功',
                showClose: true
              })
              getTableData()
              closeAddDialog()
            }
          }
          break
        case 'edit':
          {
            const res = await updateTerminal(addForm.value)
            if (res.code === 0) {
              ElMessage({
                type: 'success',
                message: '编辑成功',
                showClose: true
              })
              getTableData()
              closeAddDialog()
            }
          }
          break
        default:
          {
            ElMessage({
              type: 'error',
              message: '未知操作',
              showClose: true
            })
          }
          break
      }
    }
  })
}

const deleteFunc = async(row) => {
  ElMessageBox.confirm('此操作将删除终端, 是否继续?', '提示', {
    confirmButtonText: '确定',
    cancelButtonText: '取消',
    type: 'warning'
  })
    .then(async() => {
      const res = await deleteTerminal('{"dev_euis":["' + row.dev_eui + '"], "user_id":' + addForm.value.user_id + '}')
      if (res.code === 0) {
        ElMessage({
          type: 'success',
          message: '删除成功!'
        })
        if (tableData.value.length === 1 && page.value > 1) {
          page.value--
        }
        getTableData()
      }
    })
}

const releaseFunc = async(row) => {
  ElMessageBox.confirm('此操作将踢终端下线, 是否继续?', '提示', {
    confirmButtonText: '确定',
    cancelButtonText: '取消',
    type: 'warning'
  })
    .then(async() => {
      const res = await downlinkTerminal('{"dev_eui":"' + row.dev_eui + '", "user_id":' + addForm.value.user_id + ', "disassociation":1}')
      if (res.code === 0) {
        ElMessage({
          type: 'success',
          message: '下线成功!'
        })
        getTableData()
      }
    })
}

const uploadFunc = (res) => {
  if (res.code === 0) {
    ElMessage({
          type: 'success',
          message: '导入成功!'
        })
  } else {
    ElMessage({
          type: 'error',
          message: res.msg,
          dangerouslyUseHTMLString: true
        })
  }
  getTableData()
}

const exportFunc = (fileName) => {
  exportTerminal(fileName, "1", tableData.value)
}

const templateFunc = (fileName) => {
  templateTerminal(fileName, "1")
}

const loadTerminalForm = () => {
  getTableData()
}

const downlinkTerminalForm = ref(null)
const initDownlinkForm = () => {
  downlinkTerminalForm.value.resetFields()
  downlinkForm.value = {
    dev_eui: '',
    dev_type: 1,
    dev_mode: '',
    addr_mode: '',
    nwk_id: '',
    nwk_addr: '',
    port: 0,
    data: ''
  }
}
const downlinkDialogForm = ref(false)
const downlinkFunc = async(row) => {
  downlinkForm.value.dev_eui = row.dev_eui
  downlinkForm.value.dev_mode = row.dev_mode
  downlinkForm.value.addr_mode = row.addr_mode
  downlinkForm.value.nwk_id = row.nwk_id
  downlinkForm.value.nwk_addr = row.nwk_addr
  downlinkDialogForm.value = true
}
const closeDownlinkDialog = () => {
  initDownlinkForm()
  downlinkDialogForm.value = false
  getTableData()
}

const enterDownlinkDialog = async() => {
  downlinkTerminalForm.value.validate(async valid => {
    if (valid) {
      const res = await downlinkTerminal(downlinkForm.value)
      if (res.code === 0) {
        ElMessage({
          type: 'success',
          message: res.msg,
          showClose: true
        })
        closeDownlinkDialog()
      }
    }
  })
}

const listUplinkTableData = ref([])
const listDownlinkTableData = ref([])
const listUplinkDialogForm = ref(false)
const listDownlinkDialogForm = ref(false)
const listUplinkFrameType = ref('uplink')
const listDownlinkFrameType = ref('uplink')
const uplinkDevEui = ref('')
const listUplinkFunc = async(row) => {
  const startDate = new Date(new Date().getTime() - (89 * 24 * 60 * 60 * 1000)).toISOString().split('T')[0]
  const endDate = new Date().toISOString().split('T')[0]
  const listUplinkTable = await getUplink({ page: 0, pageSize: 50, dev_eui: row.dev_eui, start_date: startDate, end_date: endDate })
  if (listUplinkTable.code === 0) {
    listUplinkTableData.value = listUplinkTable.data.list
  }
  const listDownlinkTable = await getDownlink({ page: 0, pageSize: 50, dev_eui: row.dev_eui, start_date: startDate, end_date: endDate })
  if (listDownlinkTable.code === 0) {
    listDownlinkTableData.value = listDownlinkTable.data.list
  }
  listUplinkDialogForm.value = true
  listDownlinkDialogForm.value = false
  uplinkDevEui.value = row.dev_eui
}
const showLossInfoFunc = async(row) => {
  ElMessage({
    title: '详情', 
    message: row.loss_info,
    dangerouslyUseHTMLString: true,
  })
}
const closeListUplinkDialog = () => {
  listUplinkFrameType.value = 'uplink'
  listDownlinkFrameType.value = 'uplink'
  listUplinkDialogForm.value = false
}
const closeListDownlinkDialog = () => {
  listUplinkFrameType.value = 'uplink'
  listDownlinkFrameType.value = 'uplink'
  listDownlinkDialogForm.value = false
}

const frame_type_options = ref([
  {
    label: '上行消息(最多50条)',
    value: 'uplink'
  },
  {
    label: '下行消息(最多50条)',
    value: 'downlink'
  },
])
const changeFrameType = (val) => {
  switch (val) {
    case 'downlink':
      listUplinkFrameType.value = 'downlink'
      listDownlinkFrameType.value = 'downlink'
      listUplinkDialogForm.value = false
      listDownlinkDialogForm.value = true
      break
    default:
      listUplinkFrameType.value = 'uplink'
      listDownlinkFrameType.value = 'uplink'
      listUplinkDialogForm.value = true
      listDownlinkDialogForm.value = false
      break
  }
}

const toUplink = () => {
  const startDate = new Date(new Date().getTime() - (89 * 24 * 60 * 60 * 1000)).toISOString().split('T')[0]
  const endDate = new Date().toISOString().split('T')[0]
  router.push({
    path:"/layout/frameManage/uplink",
    query:{
        "page":1,
        "pageSize":50,
        "dev_eui":uplinkDevEui.value,
        "start_date":startDate,
        "end_date":endDate
    }
  })
}

const toDownlink = () => {
  const startDate = new Date(new Date().getTime() - (89 * 24 * 60 * 60 * 1000)).toISOString().split('T')[0]
  const endDate = new Date().toISOString().split('T')[0]
  router.push({
    path:"/layout/frameManage/downlink",
    query:{
        "page":1,
        "pageSize":50,
        "dev_eui":uplinkDevEui.value,
        "start_date":startDate,
        "end_date":endDate
    }
  })
}

const showDevEuiTip = () => {
  ElMessage({
    title: '说明',
    message: '请输入16个16进制字符，例如：0000000000000001。注：不能为全0',
    type: 'info',
    showClose: true,
    duration: 3000
  })
}

const showNwkIdTip = () => {
  ElMessage({
    title: '说明',
    message: '请输入2个16进制字符，例如：01',
    type: 'info',
    showClose: true,
    duration: 3000
  })
}

const showNwkAddrTip = () => {
  ElMessage({
    title: '说明',
    message: '请输入6个16进制字符，例如：000001',
    type: 'info',
    showClose: true,
    duration: 3000
  })
}

const showRootKeyTip = () => {
  ElMessage({
    title: '说明',
    message: '请输入32个16进制字符，例如：0102030405060708090A0B0C0D0E0F10',
    type: 'info',
    showClose: true,
    duration: 3000
  })
}

const showGwIdTip = () => {
  ElMessage({
    title: '说明',
    message: '不指定时输入空，指定时输入16个16进制字符，例如：8C3F64C81C203000',
    type: 'info',
    showClose: true,
    duration: 3000
  })
}

const showDescriptionTip = () => {
  ElMessage({
    title: '说明',
    message: '最多输入64个字符',
    type: 'info',
    showClose: true,
    duration: 3000
  })
}

const showPortTip = () => {
  ElMessage({
    title: '说明',
    message: '请输入0～255',
    type: 'info',
    showClose: true,
    duration: 3000
  })
}

const showDataTip = () => {
  ElMessage({
    title: '说明',
    message: '请输入偶数个16进制字符',
    type: 'info',
    showClose: true,
    duration: 3000
  })
}

</script>

<style scoped lang="scss">
.button-box {
  padding: 10px 20px;
  .el-button {
    float: right;
  }
}
.warning {
  color: #dc143c;
}
.table-container {
  overflow-x: auto;
  width: 100%;
  
  .el-table {
    .cell {
      white-space: nowrap;
      overflow: hidden;
      text-overflow: ellipsis;
    }
  }
}
</style>
