<template>
  <div>
    <div class="gva-search-box">
      <el-form ref="searchForm" :inline="true" :model="searchInfo">
        <el-form-item label="上行时间">
          <el-date-picker
            v-model="dateRange"
            type="daterange"
            range-separator="至"
            start-placeholder="开始日期"
            end-placeholder="结束日期"
            :disabled-date="disabledDate"
            :shortcuts="shortcuts"
            format="YYYY-MM-DD"
            value-format="YYYY-MM-DD"
            style="width: 240px"
            @change="changeDate"
          />
        </el-form-item>
        <el-form-item label="设备EUI">
          <el-input v-model="searchInfo.dev_eui" maxlength="16" style="width:180px" />
        </el-form-item>
        <el-form-item label="数据">
          <el-input v-model="searchInfo.data" style="width:180px" />
        </el-form-item>
        <el-form-item label="数据类型">
          <el-select v-model="searchInfo.data_type" style="width:100px" @change="onSubmit">
            <el-option label="hex" :value="0" />
            <el-option label="字符" :value="1" />
          </el-select>
        </el-form-item>
        <el-form-item label="自动刷新">
          <el-select v-model="autoRefreshInterval" style="width:100px" @change="onRefreshIntervalChange">
            <el-option label="不刷新" :value="0" />
            <el-option label="3秒" :value="3" />
            <el-option label="5秒" :value="5" />
            <el-option label="10秒" :value="10" />
          </el-select>
        </el-form-item>
        <el-form-item>
          <el-button type="primary" icon="search" @click="onSubmit">查询</el-button>
          <el-button icon="refresh" @click="onReset">重置</el-button>
        </el-form-item>
      </el-form>
    </div>
    <div class="gva-table-box">
	  <div class="gva-btn-list">
        <el-button icon="delete" :disabled="!uplinks.length" style="margin-left: 10px;" @click="onDelete()">删除</el-button>
        <el-button type="primary" icon="upload" style="margin-left:10px;" @click="exportFunc('上行数据.xlsx')">导出本页</el-button>
        <el-button type="primary" icon="upload" style="margin-left:10px;" @click="exportAllFunc('上行数据.xlsx')">导出所有</el-button>
        <el-button type="primary" icon="delete" style="margin-left:10px;" @click="cleanFunc()">清空</el-button>
      </div>
      <el-table :data="tableData" :style="{'max-height': '662px'}" style="overflow-y:auto;" @sort-change="sortChange" row-key="id" @selection-change="handleSelectionChange">
        <el-table-column type="selection" width="40" />
        <el-table-column align="left" label="上行时间" min-width="80" prop="uplink_time" :show-overflow-tooltip='true' />
        <el-table-column align="left" label="设备EUI" min-width="80" prop="dev_eui" :show-overflow-tooltip='true' />
        <el-table-column align="left" label="网关ID" min-width="80" prop="gw_id" :show-overflow-tooltip='true' />
        <el-table-column align="left" label="RSSI" min-width="40" prop="rssi" :show-overflow-tooltip='true' />
        <el-table-column align="left" label="SNR" min-width="40" prop="snr" :show-overflow-tooltip='true' />
        <el-table-column align="left" label="发射功率" min-width="40" prop="txp" :show-overflow-tooltip='true' />
        <el-table-column align="left" label="频偏" min-width="40" prop="freq_offset" :show-overflow-tooltip='true' />
        <el-table-column align="left" label="Cnt" min-width="40" prop="cnt" :show-overflow-tooltip='true' />
        <!-- <el-table-column align="left" label="Port" min-width="40" prop="port" :show-overflow-tooltip='true' /> -->
        <el-table-column align="left" label="数据长度" min-width="40" prop="len" :show-overflow-tooltip='true' />
        <el-table-column align="left" label="上行数据" min-width="80" prop="data" :show-overflow-tooltip='true'>
          <template #default="scope">
            <div @click="showRouteInfosFunc(scope.row)">
              <text style="text-decoration: underline; color: blue">{{scope.row.data}}</text>
            </div>
          </template>
        </el-table-column>
		  <el-table-column align="left" fixed="right" label="操作" width="200">
          <template #default="scope">
            <el-button icon="delete" type="primary" link @click="deleteFunc(scope.row)">删除</el-button>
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
	  <el-dialog v-model="cleanDialogForm" :before-close="closeCleanDialog" :title='"清空数据"'>
      <el-form ref="cleanDataForm" :model="cleanForm" label-width="100px">
        <el-form-item label="保留数据天数" prop="day" style="width:100%">
          <el-input v-model="cleanForm.day" placeholder="输入0表示清空本账号所有上行数据" maxlength="3" style="width:250px" />
        </el-form-item>
      </el-form>
      <template #footer>
        <div class="dialog-footer">
          <el-button @click="closeCleanDialog">取 消</el-button>
          <el-button type="primary" @click="enterCleanDialog">确 定</el-button>
        </div>
      </template>
    </el-dialog>
  </div>
</template>

<script>
export default {
  name: 'Uplink',
}
</script>

<script setup>
import {
  getUplink,
  exportUplink,
  exportAllUplink,
  deleteUplink,
} from '@/api/uplink'
import { toSQLLine } from '@/utils/stringFun'
import { ref, onUnmounted } from 'vue'
import { useRoute } from 'vue-router'
import { ElMessage, ElMessageBox } from 'element-plus'

const route = useRoute()
const uplinks = ref([])
const page = ref(1)
const total = ref(0)
const pageSize = ref(10)
const tableData = ref([])
const searchInfo = ref({})
const cleanForm = ref({ day: '', dev_eui: '' })

// 初始化日期范围为今天
const initDateRange = () => {
  const today = new Date()
  const dateStr = today.toISOString().split('T')[0]
  return [dateStr, dateStr]
}

const dateRange = ref(initDateRange())

// 禁用未来日期
const disabledDate = (time) => {
  return (time.getTime() > Date.now()) || (time.getTime() < Date.now() - 3600 * 1000 * 24 * 90)
}

// 快捷选项
const shortcuts = [
  {
    text: '今天',
    value: () => {
      const end = new Date()
      const start = new Date()
      start.setTime(start.getTime())
      return [start, end]
    }
  },
  {
    text: '昨天',
    value: () => {
      const end = new Date()
      const start = new Date()
      start.setTime(start.getTime() - 3600 * 1000 * 24)
      end.setTime(end.getTime() - 3600 * 1000 * 24)
      return [start, end]
    }
  },
  {
    text: '最近一周',
    value: () => {
      const end = new Date()
      const start = new Date()
      start.setTime(start.getTime() - 3600 * 1000 * 24 * 7)
      return [start, end]
    }
  },
  {
    text: '最近一个月',
    value: () => {
      const end = new Date()
      const start = new Date()
      start.setTime(start.getTime() - 3600 * 1000 * 24 * 30)
      return [start, end]
    }
  }
]

// 初始化日期范围（默认今天）
const initDate = () => {
  const today = new Date()
  const dateStr = today.toISOString().split('T')[0]
  dateRange.value = [dateStr, dateStr]
  searchInfo.value.start_date = dateStr
  searchInfo.value.end_date = dateStr
}

// 日期范围改变事件
const changeDate = (val) => {
  if (val && val.length === 2) {
    searchInfo.value.start_date = val[0]
    searchInfo.value.end_date = val[1]
  } else {
    searchInfo.value.start_date = ''
    searchInfo.value.end_date = ''
  }
}

const onReset = () => {
  searchInfo.value = {}
  dateRange.value = []
  initDate()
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
  const table = await getUplink({ page: page.value, pageSize: pageSize.value, ...searchInfo.value })
  if (table.code === 0) {
    tableData.value = table.data.list
    total.value = table.data.total
    page.value = table.data.page
    pageSize.value = table.data.pageSize
  }
}

// 初始查询
const initGetTableData = async() => {
  // 初始化日期范围
  initDate()
  
  if ((route.query.dev_eui != undefined && route.query.dev_eui.length == 16) && 
      (route.query.page != undefined && route.query.page > 0) && 
      (route.query.pageSize != undefined && route.query.pageSize > 0)) {
    page.value = route.query.page
    pageSize.value = route.query.pageSize
    searchInfo.value.dev_eui = route.query.dev_eui
    if (route.query.start_date && route.query.end_date) {
      searchInfo.value.start_date = route.query.start_date
      searchInfo.value.end_date = route.query.end_date
      dateRange.value = [route.query.start_date, route.query.end_date]
    }
  }
  getTableData()
}
initGetTableData()

// 批量操作
const handleSelectionChange = (val) => {
  uplinks.value = val
}

const onDelete = async() => {
  ElMessageBox.confirm('确定要删除?', '提示', {
    confirmButtonText: '确定',
    cancelButtonText: '取消',
    type: 'warning'
  })
    .then(async() => {
      const ids = uplinks.value.map(item => item.id)
      const tableIndexs = uplinks.value.map(item => item.table_index)
      const res = await deleteUplink('{"ids":['+ids+'],"table_indexs":['+tableIndexs+']}')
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

const deleteFunc = async(row) => {
  ElMessageBox.confirm('此操作将删除上行数据, 是否继续?', '提示', {
    confirmButtonText: '确定',
    cancelButtonText: '取消',
    type: 'warning'
  })
    .then(async() => {
      const res = await deleteUplink('{"ids":['+row.id+'],"table_indexs":['+row.table_index+']}')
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

const cleanDataForm = ref(null)
const initCleanForm = () => {
  cleanDataForm.value.resetFields()
  cleanForm.value = {
    day: '',
    dev_eui: ''
  }
}
const cleanDialogForm = ref(false)
const cleanFunc = async() => {
  cleanDialogForm.value = true
}
const showRouteInfosFunc = async(row) => {
  ElMessage({
    title: '详情', 
    message: row.route_infos,
    dangerouslyUseHTMLString: true,
  })
}
const closeCleanDialog = () => {
  initCleanForm()
  cleanDialogForm.value = false
}
const enterCleanDialog = async() => {
  const devEui = searchInfo.value.dev_eui || ''  
  const confirmMsg = devEui ? `此操作将删除终端${devEui}的上行数据, 是否继续?` : `此操作将删除所有终端的上行数据, 是否继续?`
  ElMessageBox.confirm(confirmMsg, '提示', {
    confirmButtonText: '确定',
    cancelButtonText: '取消',
    type: 'warning'
  })
    .then(async() => {
      const res = await deleteUplink('{"day":"'+cleanForm.value.day+'","dev_eui":"'+devEui+'"}')
      if (res.code === 0) {
        ElMessage({
          type: 'success',
          message: '删除成功!'
        })
        closeCleanDialog()
        getTableData()
      }
    })
}

const exportFunc = (fileName) => {
  exportUplink(tableData.value, fileName)
}

const exportAllFunc = (fileName) => {
  const searchAllInfo = {
    start_date: searchInfo.value.start_date,
    end_date: searchInfo.value.end_date,
    dev_eui: searchInfo.value.dev_eui,
    data: searchInfo.value.data,
    orderKey: searchInfo.value.orderKey,
    desc: !!searchInfo.value.desc,
    fileName: fileName,
  };
  exportAllUplink(searchAllInfo);
}

// 自动刷新
const autoRefreshInterval = ref(0)
let refreshTimer = null

const onRefreshIntervalChange = (val) => {
  if (refreshTimer) {
    clearInterval(refreshTimer)
    refreshTimer = null
  }
  if (val > 0) {
    refreshTimer = setInterval(() => {
      getTableData()
    }, val * 1000)
  }
}

onUnmounted(() => {
  if (refreshTimer) {
    clearInterval(refreshTimer)
  }
})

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
