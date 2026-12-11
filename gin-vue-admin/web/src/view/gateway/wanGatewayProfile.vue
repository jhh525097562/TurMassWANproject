<template>
  <div>
    <div class="gva-search-box">
      <el-form ref="searchForm" :inline="true" :model="searchInfo">
        <el-form-item label="模板名">
          <el-input v-model="searchInfo.profile_name" maxlength="128" />
        </el-form-item>
        <el-form-item>
          <el-button type="primary" icon="search" @click="onSubmit">查询</el-button>
          <el-button icon="refresh" @click="onReset">重置</el-button>
        </el-form-item>
      </el-form>
    </div>
    <div class="gva-table-box">
      <div class="gva-btn-list">
        <el-button type="primary" icon="plus" @click="openDialog('add')">新增</el-button>
        <el-button icon="delete" :disabled="!profiles.length" style="margin-left: 10px;" @click="onDelete()">删除</el-button>
        <el-select v-model="addForm.user_id" placeholder="请选择" style="margin-left: 10px; width:180px" @change="loadProfileForm" v-if="userStore.userInfo.ID===1">
          <el-option
            v-for="item in user_options"
            :key="item.ID"
            :label="`${item.userName}`"
            :value="item.ID"
          />
        </el-select>
      </div>
      <el-table :data="tableData" :style="{'max-height': '842px'}" style="overflow-y:auto;" @sort-change="sortChange" @selection-change="handleSelectionChange">
        <el-table-column type="selection" width="40" fixed="left" :selectable="(row) => row.user_id !== 1 || userStore.userInfo.ID === 1" />
        <el-table-column align="left" label="模板名" min-width="180" prop="profile_name" :show-overflow-tooltip='true' />
        <el-table-column align="left" label="主信道号" min-width="100" prop="freq_major" :show-overflow-tooltip='true' />
        <el-table-column align="left" label="次信道号" min-width="100" prop="freq_minor" :show-overflow-tooltip='true' />
        <el-table-column align="left" label="时隙结构" min-width="180" prop="slot_cfg" :show-overflow-tooltip='true' />
        <el-table-column align="left" label="TDD数量" min-width="110" prop="tdd_num" :show-overflow-tooltip='true' />
        <el-table-column align="left" label="速率种类" min-width="100" prop="rate_num" :show-overflow-tooltip='true' />
        <el-table-column align="left" label="速率配置" min-width="230" prop="rate_cfg_desc">
          <template #default="scope">
            <div v-html="scope.row.rate_cfg_desc"></div>
          </template>
        </el-table-column>
        
        <el-table-column align="left" fixed="right" label="操作" width="200">
          <template #default="scope">
            <el-button v-if="(scope.row.user_id===1) && (userStore.userInfo.ID !== 1)" icon="edit" type="primary" link @click="editFunc(scope.row)" :disabled="true">编辑</el-button>
            <el-button v-if="(scope.row.user_id!==1) || (userStore.userInfo.ID === 1)" icon="edit" type="primary" link @click="editFunc(scope.row)">编辑</el-button>
            <el-button v-if="(scope.row.user_id===1) && (userStore.userInfo.ID !== 1)" icon="delete" type="primary" link @click="deleteFunc(scope.row)" :disabled="true">删除</el-button>
            <el-button v-if="(scope.row.user_id!==1) || (userStore.userInfo.ID === 1)" icon="delete" type="primary" link @click="deleteFunc(scope.row)">删除</el-button>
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
    <el-dialog v-model="addDialogForm" :before-close="closeAddDialog" :title="addDialogTitle">
      <el-form ref="addProfileForm" :inline="true" :model="addForm" :rules="addRules" label-width="140px">
        <el-form-item label="模板名" prop="profile_name" style="width:47%">
          <div style="display: flex; align-items: center; gap: 5px;">
            <el-input v-model="addForm.profile_name" autocomplete="off" maxlength="128" />
            <el-button type="info" size="small" circle @click="showProfileNameTip">?</el-button>
          </div>
        </el-form-item>
        <el-form-item label="" style="width:47%">
        </el-form-item>
        <el-form-item label="主信道号" prop="freq_major" style="width:47%">
          <div style="display: flex; align-items: center; gap: 5px;">
            <el-select v-model="addForm.freq_major" placeholder="请选择" style="width:100%" @change="changeFreq">
              <el-option
                v-for="item in freq_major_options"
                :key="item.value"
                :label="item.label"
                :value="item.value"
              />
            </el-select>
            <div style="width: 32px; height: 32px;"></div>
          </div>
        </el-form-item>
        <el-form-item label="次信道号" prop="freq_minor" style="width:47%">
          <div style="display: flex; align-items: center; gap: 5px;">
            <el-select v-model="addForm.freq_minor" placeholder="请选择" style="width:100%" @change="changeFreq">
              <el-option
                v-for="item in freq_minor_options"
                :key="item.value"
                :label="item.label"
                :value="item.value"
              />
            </el-select>
            <div style="width: 32px; height: 32px;"></div>
          </div>
        </el-form-item>
        <el-form-item label="频率" prop="freq" style="width:47%">
          <div style="display: flex; align-items: center; gap: 5px;">
            <el-input v-model.number="addForm.freq" autocomplete="off" maxlength="3" :disabled="true" />
            <el-button type="info" size="small" circle @click="showFreqTip">?</el-button>
          </div>
        </el-form-item>
        <el-form-item label="时隙结构" prop="slot_cfg_value" style="width:47%">
          <div style="display: flex; align-items: center; gap: 5px;">
            <el-select v-model="addForm.slot_cfg_value" placeholder="请选择" style="width:100%">
              <el-option
                v-for="item in slot_cfg_options"
                :key="item.value"
                :label="item.label"
                :value="item.value"
              />
            </el-select>
            <div style="width: 32px; height: 32px;"></div>
          </div>
        </el-form-item>
        <el-form-item label="TDD数量" prop="tdd_num" style="width:47%">
          <div style="display: flex; align-items: center; gap: 5px;">
            <el-select v-model="addForm.tdd_num" placeholder="请选择" style="width:100%">
              <el-option
                v-for="item in tdd_num_options"
                :key="item.value"
                :label="item.label"
                :value="item.value"
              />
            </el-select>
            <div style="width: 32px; height: 32px;"></div>
          </div>
        </el-form-item>
        <el-form-item label="速率种类" prop="rate_num" style="width:47%">
          <div style="display: flex; align-items: center; gap: 5px;">
            <el-select v-model="addForm.rate_num" placeholder="请选择" style="width:100%">
              <el-option
                v-for="item in rate_num_options"
                :key="item.value"
                :label="item.label"
                :value="item.value"
              />
            </el-select>
            <div style="width: 32px; height: 32px;"></div>
          </div>
        </el-form-item>
        <el-form-item label="速率1" prop="rate_mode1" style="width:47%">
          <div style="display: flex; align-items: center; gap: 5px;">
            <el-select v-model="addForm.rate_mode1" placeholder="请选择" style="width:100%">
              <el-option
                v-for="item in rate_mode_options"
                :key="item.value"
                :label="item.label"
                :value="item.value"
              />
            </el-select>
            <div style="width: 32px; height: 32px;"></div>
          </div>
        </el-form-item>
        <el-form-item label="" style="width:47%">
        </el-form-item>
        <el-form-item label="上行长度1" prop="uplink_len1" style="width:47%">
          <div style="display: flex; align-items: center; gap: 5px;">
            <el-input v-model.number="addForm.uplink_len1" autocomplete="off" maxlength="3" />
            <el-button type="info" size="small" circle @click="showUplinkLenTip">?</el-button>
          </div>
        </el-form-item>
        <el-form-item label="下行长度1" prop="downlink_len1" style="width:47%">
          <div style="display: flex; align-items: center; gap: 5px;">
            <el-input v-model.number="addForm.downlink_len1" autocomplete="off" maxlength="3" />
            <el-button type="info" size="small" circle @click="showDownlinkLenTip">?</el-button>
          </div>
        </el-form-item>
        <el-form-item label="速率2" prop="rate_mode2" style="width:47%" v-if="addForm.rate_num > 1">
          <div style="display: flex; align-items: center; gap: 5px;">
            <el-select v-model="addForm.rate_mode2" placeholder="请选择" style="width:100%">
              <el-option
                v-for="item in rate_mode_options"
                :key="item.value"
                :label="item.label"
                :value="item.value"
              />
            </el-select>
            <div style="width: 32px; height: 32px;"></div>
          </div>
        </el-form-item>
        <el-form-item label="" style="width:47%" v-if="addForm.rate_num > 1">
        </el-form-item>
        <el-form-item label="上行长度2" prop="uplink_len2" style="width:47%" v-if="addForm.rate_num > 1">
          <div style="display: flex; align-items: center; gap: 5px;">
            <el-input v-model.number="addForm.uplink_len2" autocomplete="off" maxlength="3" />
            <el-button type="info" size="small" circle @click="showUplinkLenTip">?</el-button>
          </div>
        </el-form-item>
        <el-form-item label="下行长度2" prop="downlink_len2" style="width:47%" v-if="addForm.rate_num > 1">
          <div style="display: flex; align-items: center; gap: 5px;">
            <el-input v-model.number="addForm.downlink_len2" autocomplete="off" maxlength="3" />
            <el-button type="info" size="small" circle @click="showDownlinkLenTip">?</el-button>
          </div>
        </el-form-item>
        <el-form-item label="速率3" prop="rate_mode3" style="width:47%" v-if="addForm.rate_num > 2">
          <div style="display: flex; align-items: center; gap: 5px;">
            <el-select v-model="addForm.rate_mode3" placeholder="请选择" style="width:100%">
              <el-option
                v-for="item in rate_mode_options"
                :key="item.value"
                :label="item.label"
                :value="item.value"
              />
            </el-select>
            <div style="width: 32px; height: 32px;"></div>
          </div>
        </el-form-item>
        <el-form-item label="" style="width:47%" v-if="addForm.rate_num > 2">
        </el-form-item>
        <el-form-item label="上行长度3" prop="uplink_len3" style="width:47%" v-if="addForm.rate_num > 2">
          <div style="display: flex; align-items: center; gap: 5px;">
            <el-input v-model.number="addForm.uplink_len3" autocomplete="off" maxlength="3" />
            <el-button type="info" size="small" circle @click="showUplinkLenTip">?</el-button>
          </div>
        </el-form-item>
        <el-form-item label="下行长度3" prop="downlink_len3" style="width:47%" v-if="addForm.rate_num > 2">
          <div style="display: flex; align-items: center; gap: 5px;">
            <el-input v-model.number="addForm.downlink_len3" autocomplete="off" maxlength="3" />
            <el-button type="info" size="small" circle @click="showDownlinkLenTip">?</el-button>
          </div>
        </el-form-item>
        <el-form-item label="速率4" prop="rate_mode4" style="width:47%" v-if="addForm.rate_num > 3">
          <div style="display: flex; align-items: center; gap: 5px;">
            <el-select v-model="addForm.rate_mode4" placeholder="请选择" style="width:100%">
              <el-option
                v-for="item in rate_mode_options"
                :key="item.value"
                :label="item.label"
                :value="item.value"
              />
            </el-select>
            <div style="width: 32px; height: 32px;"></div>
          </div>
        </el-form-item>
        <el-form-item label="" style="width:47%" v-if="addForm.rate_num > 3">
        </el-form-item>
        <el-form-item label="上行长度4" prop="uplink_len4" style="width:47%" v-if="addForm.rate_num > 3">
          <div style="display: flex; align-items: center; gap: 5px;">
            <el-input v-model.number="addForm.uplink_len4" autocomplete="off" maxlength="3" />
            <el-button type="info" size="small" circle @click="showUplinkLenTip">?</el-button>
          </div>
        </el-form-item>
        <el-form-item label="下行长度4" prop="downlink_len4" style="width:47%" v-if="addForm.rate_num > 3">
          <div style="display: flex; align-items: center; gap: 5px;">
            <el-input v-model.number="addForm.downlink_len4" autocomplete="off" maxlength="3" />
            <el-button type="info" size="small" circle @click="showDownlinkLenTip">?</el-button>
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
  </div>
</template>

<script>
export default {
  name: 'GatewayProfile',
}
</script>

<script setup>
import {
  addGatewayProfile,
  deleteGatewayProfile,
  updateGatewayProfile,
  getGatewayProfile,
  getGatewayProfileById,
} from '@/api/gatewayProfile'
import { getUserList } from '@/api/user'
import { useUserStore } from '@/pinia/modules/user'
import { toSQLLine } from '@/utils/stringFun'
import { buildFreqMajorOptions, buildFreqMinorOptions, getGatewayFrequency } from '@/utils/gatewayFrequency.mjs'
import { computed, ref } from 'vue'
import { ElMessage, ElMessageBox } from 'element-plus'

const userStore = useUserStore()
const profiles = ref([])
const addForm = ref({
  id: 0,
  profile_name: '',
  dev_type: 1,
  freq_major: 1,
  freq_minor: 1,
  freq: 470300000,
  nwk_num: 1,
  tdd_num: 1,
  slot_cfg_value: '1111',
  rate_num: 1,
  rate_mode1: 3,
  uplink_len1: 30,
  downlink_len1: 30,
  rate_mode2: 3,
  uplink_len2: 30,
  downlink_len2: 30,
  rate_mode3: 3,
  uplink_len3: 30,
  downlink_len3: 30,
  rate_mode4: 3,
  uplink_len4: 30,
  downlink_len4: 30,
  rate_cfgs: [{rate_mode:3, uplink_len:30, downlink_len:30}, {rate_mode:3, uplink_len:30, downlink_len:30}, {rate_mode:3, uplink_len:30, downlink_len:30}, {rate_mode:3, uplink_len:30, downlink_len:30}],
  user_id:  userStore.userInfo.ID,
})
const freq_major_options = computed(() => buildFreqMajorOptions(addForm.value.freq_minor))
const freq_minor_options = computed(() => buildFreqMinorOptions(addForm.value.freq_major))
const nwk_num_options = ref([
  { label: '1', value: 1 },
  { label: '2', value: 2 },
  { label: '3', value: 3 },
  { label: '4', value: 4 },
  { label: '5', value: 5 },
  { label: '6', value: 6 },
  { label: '7', value: 7 },
  { label: '8', value: 8 },
  { label: '9', value: 9 },
  { label: '10', value: 10 },
  { label: '11', value: 11 },
  { label: '12', value: 12 },
  { label: '13', value: 13 },
  { label: '14', value: 14 },
  { label: '15', value: 15 },
  { label: '16', value: 16 },
  { label: '17', value: 17 },
  { label: '18', value: 18 },
  { label: '19', value: 19 },
  { label: '20', value: 20 },
  { label: '21', value: 21 },
  { label: '22', value: 22 },
  { label: '23', value: 23 },
  { label: '24', value: 24 },
  { label: '25', value: 25 },
  { label: '26', value: 26 },
  { label: '27', value: 27 },
  { label: '28', value: 28 },
  { label: '29', value: 29 },
  { label: '30', value: 30 },
  { label: '31', value: 31 },
  { label: '32', value: 32 },
])
const slot_cfg_options = ref([
  { label: 'BCN+BRD+UP+DOWN', value: '1111' },
  { label: 'BCN+UP+DOWN', value: '1011' },
  { label: 'BCN+BRD+UP', value: '1110' },
  { label: 'BCN+BRD', value: '1100' },
  { label: 'BCN+UP', value: '1010' },
  { label: 'BCN+DOWN', value: '1001' },
  { label: 'BCN', value: '1000' },
])
const tdd_num_options = ref([
{ label: '1', value: 1 },
  { label: '2', value: 2 },
  { label: '3', value: 3 },
  { label: '4', value: 4 },
  { label: '5', value: 5 },
  { label: '6', value: 6 },
  { label: '7', value: 7 },
  { label: '8', value: 8 },
  { label: '9', value: 9 },
  { label: '10', value: 10 },
  { label: '11', value: 11 },
  { label: '12', value: 12 },
  { label: '13', value: 13 },
  { label: '14', value: 14 },
  { label: '15', value: 15 },
  { label: '16', value: 16 },
  { label: '17', value: 17 },
  { label: '18', value: 18 },
  { label: '19', value: 19 },
  { label: '20', value: 20 },
  { label: '21', value: 21 },
  { label: '22', value: 22 },
  { label: '23', value: 23 },
  { label: '24', value: 24 },
  { label: '25', value: 25 },
  { label: '26', value: 26 },
  { label: '27', value: 27 },
  { label: '28', value: 28 },
  { label: '29', value: 29 },
  { label: '30', value: 30 },
  { label: '31', value: 31 },
  { label: '32', value: 32 },
  { label: '33', value: 33 },
  { label: '34', value: 34 },
  { label: '35', value: 35 },
  { label: '36', value: 36 },
  { label: '37', value: 37 },
  { label: '38', value: 38 },
  { label: '39', value: 39 },
  { label: '40', value: 40 },
  { label: '41', value: 41 },
  { label: '42', value: 42 },
  { label: '43', value: 43 },
  { label: '44', value: 44 },
  { label: '45', value: 45 },
  { label: '46', value: 46 },
  { label: '47', value: 47 },
  { label: '48', value: 48 },
  { label: '49', value: 49 },
  { label: '50', value: 50 },
  { label: '51', value: 51 },
  { label: '52', value: 52 },
  { label: '53', value: 53 },
  { label: '54', value: 54 },
  { label: '55', value: 55 },
  { label: '56', value: 56 },
  { label: '57', value: 57 },
  { label: '58', value: 58 },
  { label: '59', value: 59 },
  { label: '60', value: 60 },
  { label: '61', value: 61 },
  { label: '62', value: 62 },
  { label: '63', value: 63 },
  { label: '64', value: 64 },
  { label: '65', value: 65 },
  { label: '66', value: 66 },
  { label: '67', value: 67 },
  { label: '68', value: 68 },
  { label: '69', value: 69 },
  { label: '70', value: 70 },
  { label: '71', value: 71 },
  { label: '72', value: 72 },
  { label: '73', value: 73 },
  { label: '74', value: 74 },
  { label: '75', value: 75 },
  { label: '76', value: 76 },
  { label: '77', value: 77 },
  { label: '78', value: 78 },
  { label: '79', value: 79 },
  { label: '80', value: 80 },
  { label: '81', value: 81 },
  { label: '82', value: 82 },
  { label: '83', value: 83 },
  { label: '84', value: 84 },
  { label: '85', value: 85 },
  { label: '86', value: 86 },
  { label: '87', value: 87 },
  { label: '88', value: 88 },
  { label: '89', value: 89 },
  { label: '90', value: 90 },
  { label: '91', value: 91 },
  { label: '92', value: 92 },
  { label: '93', value: 93 },
  { label: '94', value: 94 },
  { label: '95', value: 95 },
  { label: '96', value: 96 },
  { label: '97', value: 97 },
  { label: '98', value: 98 },
  { label: '99', value: 99 },
  { label: '100', value: 100 },
])
const rate_num_options = ref([
  { label: '1', value: 1 },
  { label: '2', value: 2 },
  { label: '3', value: 3 },
  { label: '4', value: 4 },
])
const rate_mode_options = ref([
  { label: '模式5/0.934kbps/-133dBm', value: 0 },
  { label: '模式6/1.868kbps/-130dBm', value: 1 },
  { label: '模式7/3.736kbps/-127dBm', value: 2 },
  { label: '模式8/7.472kbps/-123dBm', value: 3 },
  { label: '模式9/14.946kbps/-120dBm', value: 4 },
  { label: '模式10/29.891kbps/-118dBm', value: 5 },
  { label: '模式11/59.783kbps/-115dBm', value: 6 },
  { label: '模式18/85.106kbps/-113dBm', value: 7 },
])

const user_options = ref([])
const type = ref('')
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
  const table = await getGatewayProfile({ page: page.value, pageSize: pageSize.value, user_id: addForm.value.user_id, dev_type: 1, ...searchInfo.value })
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
  profiles.value = val
}

const onDelete = async() => {
  ElMessageBox.confirm('确定要删除?', '提示', {
    confirmButtonText: '确定',
    cancelButtonText: '取消',
    type: 'warning'
  })
    .then(async() => {
      const ids = profiles.value.map(item => item.id)
      const res = await deleteGatewayProfile({ ids })
      if (res.code === 0) {
        ElMessage({
          type: 'success',
          message: res.msg
        })
        if (tableData.value.length === ids.length && page.value > 1) {
          page.value--
        }
        getTableData()
      }
    })
}

// 弹窗相关
const addProfileForm = ref(null)
const initAddForm = () => {
  addForm.value.id = 0
  addForm.value.profile_name = ''
  addForm.value.dev_type = 1
  addForm.value.freq_major = 1
  addForm.value.freq_minor = 1
  addForm.value.freq = 470300000
  addForm.value.nwk_num = 1
  addForm.value.tdd_num = 1
  addForm.value.slot_cfg_value = '1111'
  addForm.value.rate_num = 1
  addForm.value.rate_mode1 = 3
  addForm.value.uplink_len1 = 30
  addForm.value.downlink_len1 = 30
  addForm.value.rate_mode2 = 3
  addForm.value.uplink_len2 = 30
  addForm.value.downlink_len2 = 30
  addForm.value.rate_mode3 = 3
  addForm.value.uplink_len3 = 30
  addForm.value.downlink_len3 = 30
  addForm.value.rate_mode4 = 3
  addForm.value.uplink_len4 = 30
  addForm.value.downlink_len4 = 30
  addForm.value.rate_cfgs = [{rate_mode:3, uplink_len:30, downlink_len:30}, {rate_mode:3, uplink_len:30, downlink_len:30}, {rate_mode:3, uplink_len:30, downlink_len:30}, {rate_mode:3, uplink_len:30, downlink_len:30}]
  addForm.value.edit = false
}

const addDialogTitle = ref('新增Profile')
const addDialogForm = ref(false)
const openDialog = (key) => {
  switch (key) {
    case 'add':
      addDialogTitle.value = '新增Profile'
      break
    case 'edit':
      addForm.value.edit = 'true'
      addDialogTitle.value = '编辑Profile'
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
  const res = await getGatewayProfileById({ id: row.id })
  addForm.value = res.data
  addForm.value.rate_mode1 = res.data.rate_cfgs[0].rate_mode
  addForm.value.uplink_len1 = res.data.rate_cfgs[0].uplink_len
  addForm.value.downlink_len1 = res.data.rate_cfgs[0].downlink_len
  if (addForm.value.rate_num > 1) {
    addForm.value.rate_mode2 = res.data.rate_cfgs[1].rate_mode
    addForm.value.uplink_len2 = res.data.rate_cfgs[1].uplink_len
    addForm.value.downlink_len2 = res.data.rate_cfgs[1].downlink_len
  }
  if (addForm.value.rate_num > 2) {
    addForm.value.rate_mode3 = res.data.rate_cfgs[2].rate_mode
    addForm.value.uplink_len3 = res.data.rate_cfgs[2].uplink_len
    addForm.value.downlink_len3 = res.data.rate_cfgs[2].downlink_len
  }
  if (addForm.value.rate_num > 3) {
    addForm.value.rate_mode4 = res.data.rate_cfgs[3].rate_mode
    addForm.value.uplink_len4 = res.data.rate_cfgs[3].uplink_len
    addForm.value.downlink_len4 = res.data.rate_cfgs[3].downlink_len
  }
  addForm.value.rate_cfgs = [{rate_mode:0, uplink_len:100, downlink_len:100}, {rate_mode:0, uplink_len:100, downlink_len:100}, {rate_mode:0, uplink_len:100, downlink_len:100}, {rate_mode:0, uplink_len:100, downlink_len:100}]
  changeFreq()
  openDialog('edit')
}

const enterAddDialog = async() => {
  addProfileForm.value.validate(async valid => {
    if (valid) {
      addForm.value.rate_cfgs[0].rate_mode = addForm.value.rate_mode1
      addForm.value.rate_cfgs[0].uplink_len = addForm.value.uplink_len1
      addForm.value.rate_cfgs[0].downlink_len = addForm.value.downlink_len1
      addForm.value.rate_cfgs[1].rate_mode = addForm.value.rate_mode2
      addForm.value.rate_cfgs[1].uplink_len = addForm.value.uplink_len2
      addForm.value.rate_cfgs[1].downlink_len = addForm.value.downlink_len2
      addForm.value.rate_cfgs[2].rate_mode = addForm.value.rate_mode3
      addForm.value.rate_cfgs[2].uplink_len = addForm.value.uplink_len3
      addForm.value.rate_cfgs[2].downlink_len = addForm.value.downlink_len3
      addForm.value.rate_cfgs[3].rate_mode = addForm.value.rate_mode4
      addForm.value.rate_cfgs[3].uplink_len = addForm.value.uplink_len4
      addForm.value.rate_cfgs[3].downlink_len = addForm.value.downlink_len4
      switch (type.value) {
        case 'add':
          {
            const res = await addGatewayProfile(addForm.value)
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
            const res = await updateGatewayProfile(addForm.value)
            if (res.code === 0) {
              ElMessage({
                type: 'success',
                message: '修改成功',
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
  ElMessageBox.confirm('此操作将删除Profile, 是否继续?', '提示', {
    confirmButtonText: '确定',
    cancelButtonText: '取消',
    type: 'warning'
  })
    .then(async() => {
      const res = await deleteGatewayProfile('{"ids":['+row.id+']}')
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

const loadProfileForm = () => {
  getTableData()
}

const changeFreq = () => {
  addForm.value.freq = getGatewayFrequency(addForm.value.freq_major, addForm.value.freq_minor)
}

const showProfileNameTip = () => {
  ElMessage({
    title: '说明',
    message: '最多输入128个字符',
    type: 'info',
    showClose: true,
    duration: 3000
  })
}

const showFreqTip = () => {
  const tip = ref('')
  const freq = ref(0)

  if (addForm.value.freq_major == 1) {
    freq.value = 470300000
  } else if (addForm.value.freq_major == 2) {
    freq.value = 472800000
  } else if (addForm.value.freq_major == 3) {
    freq.value = 470800000
  } else if (addForm.value.freq_major == 4) {
    freq.value = 473300000
  } else if (addForm.value.freq_major == 5) {
    freq.value = 471300000
  } else if (addForm.value.freq_major == 6) {
    freq.value = 473800000
  } else if (addForm.value.freq_major == 7) {
    freq.value = 471800000
  } else if (addForm.value.freq_major == 8) {
    freq.value = 474300000
  } else if (addForm.value.freq_major == 9) {
    freq.value = 472300000
  } else {
    freq.value = 474800000
  }
  tip.value = String(freq.value) + ' '
  for (var i = 1; i < 8; i++) {
    freq.value = freq.value + 5000000
    tip.value = tip.value + ', ' + String(freq.value)
  }

  ElMessage({
    title: '说明',
    message: tip,
    type: 'info',
    showClose: true,
    duration: 3000
  })
}

const showUplinkLenTip = () => {
  ElMessage({
    title: '说明',
    message: '单位字节，速率模式5～8时，取值范围为1～245；速率模式9～11时，取值范围为1～401；速率模式18时，取值范围为1～505',
    type: 'info',
    showClose: true,
    duration: 3000
  })
}

const showDownlinkLenTip = () => {
  ElMessage({
    title: '说明',
    message: '单位字节，速率模式5～8时，取值范围为1～245；速率模式9～11时，取值范围为1～401；速率模式18时，取值范围为1～505',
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
</style>
