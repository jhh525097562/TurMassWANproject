<template>
  <div>
    <div class="gva-search-box">
      <el-form ref="searchForm" :inline="true" :model="searchInfo">
        <el-form-item label="网关ID">
          <el-input v-model="searchInfo.gw_id" maxlength="16" />
        </el-form-item>
        <el-form-item label="网关描述">
          <el-input v-model="searchInfo.description" maxlength="64" />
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
        <el-button icon="delete" :disabled="!gateways.length" style="margin-left: 10px;" @click="onDelete()">删除</el-button>
		    <el-button type="primary" icon="upload" style="margin-left: 10px;" :disabled="addForm.user_id===1" @click="exportFunc('网关信息.xlsx')">导出</el-button>
        <el-upload :action="`/gateway/import?dev_type=1&user_id=`+addForm.user_id" :headers="{'x-token':userStore.token}" :on-error="uploadFunc" :on-success="uploadFunc" :show-file-list="false">
          <el-button type="primary" icon="download" style="margin-left: 10px;" :disabled="addForm.user_id===1">导入</el-button>
        </el-upload>
        <el-button type="success" icon="upload" style="margin-left: 10px;" :disabled="addForm.user_id===1" @click="templateFunc('网关导入模板.xlsx')">下载导入模板</el-button>
        <el-select v-model="addForm.user_id" placeholder="请选择" style="margin-left: 10px; width:180px" @change="loadGatewayForm" v-if="userStore.userInfo.ID===1">
          <el-option
            v-for="item in user_options"
            :key="item.ID"
            :label="`${item.userName}`"
            :value="item.ID"
          />
        </el-select>
      </div>
      <el-table :data="tableData" :style="{'max-height': '840px'}" style="overflow-y:auto;" @sort-change="sortChange" @selection-change="handleSelectionChange">
        <el-table-column type="selection" width="40" fixed="left" />
        <el-table-column align="left" label="网关ID" min-width="180" prop="gw_id" sortable="custom" :show-overflow-tooltip='true' fixed="left">
          <template #default="scope" v-if="userStore.userInfo.ID!==1">
            <div @click="listBroadcastFunc(scope.row)">
              <text style="text-decoration: underline; color: blue">{{scope.row.gw_id}}</text>
            </div>
          </template>
        </el-table-column>
        <el-table-column align="left" label="主信道号" min-width="110" prop="freq_major" sortable="custom" :show-overflow-tooltip='true' />
        <el-table-column align="left" label="次信道号" min-width="110" prop="freq_minor" sortable="custom" :show-overflow-tooltip='true' />
        <el-table-column align="left" label="时隙结构" min-width="180" prop="slot_cfg" :show-overflow-tooltip='true' />
        <el-table-column align="left" label="TDD数量" min-width="110" prop="tdd_num" sortable="custom" :show-overflow-tooltip='true' />
        <el-table-column align="left" label="速率种类" min-width="110" prop="rate_num" sortable="custom" :show-overflow-tooltip='true' />
        <el-table-column align="left" label="速率配置" min-width="230" prop="rate_cfg_desc">
          <template #default="scope">
            <div v-html="scope.row.rate_cfg_desc"></div>
          </template>
        </el-table-column>
        <el-table-column align="left" label="心跳时间" min-width="150" prop="alive_time" :show-overflow-tooltip='true'>
          <template #default="scope">
            <div @click="showAliveDetailFunc(scope.row)">
              <text style="text-decoration: underline; color: blue">{{scope.row.alive_time}}</text>
            </div>
          </template>
        </el-table-column>
        <el-table-column align="left" label="帧长(毫秒)" min-width="120" prop="frame_len" :show-overflow-tooltip='true' />
        <el-table-column align="left" label="描述" min-width="120" prop="description" sortable="custom" :show-overflow-tooltip='true' />

        <el-table-column align="left" fixed="right" label="操作" width="470">
          <template #default="scope">
            <el-button icon="edit" type="primary" link @click="editFunc(scope.row)">编辑</el-button>
            <el-button icon="delete" type="primary" link @click="deleteFunc(scope.row)">删除</el-button>
            <el-button icon="bottom" type="primary" link @click="downlinkFunc(scope.row)">广播</el-button>
            <el-button icon="bottom" type="primary" link @click="configFunc(scope.row)">推送</el-button>
            <el-button icon="bottom" type="primary" link @click="scanFunc(scope.row)">扫频</el-button>
            <el-button v-if="scope.row.slot_cfg!=='BCN+BRD+UP+DOWN'" icon="bottom" type="primary" link @click="testFunc(scope.row)" :disabled="true">开启特定测试</el-button>
            <el-button v-if="scope.row.test_mode==='0' && scope.row.slot_cfg==='BCN+BRD+UP+DOWN'" icon="bottom" type="primary" link @click="testFunc(scope.row)">开启特定测试</el-button>
            <el-button v-if="scope.row.test_mode==='1' && scope.row.slot_cfg==='BCN+BRD+UP+DOWN'" icon="bottom" type="primary" link @click="testFunc(scope.row)">停止单向测试</el-button>
            <el-button v-if="scope.row.test_mode==='2' && scope.row.slot_cfg==='BCN+BRD+UP+DOWN'" icon="bottom" type="primary" link @click="testFunc(scope.row)">停止双向测试</el-button>
            <el-button v-if="scope.row.test_mode==='3' && scope.row.slot_cfg==='BCN+BRD+UP+DOWN'" icon="bottom" type="primary" link @click="testFunc(scope.row)">停止入网测试</el-button>
            <el-button v-if="scope.row.test_mode==='4' && scope.row.slot_cfg==='BCN+BRD+UP+DOWN'" icon="bottom" type="primary" link @click="testFunc(scope.row)">停止稳定测试</el-button>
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
      <el-form ref="addGatewayForm" :inline="true" :model="addForm" :rules="addRules" label-width="140px">
        <el-form-item label="网关ID" prop="gw_id" style="width:47%">
          <div style="display: flex; align-items: center; gap: 5px;">
            <el-input v-model="addForm.gw_id" autocomplete="off" maxlength="16" :disabled="addForm.edit" />
            <el-button type="info" size="small" circle @click="showGwIdTip">?</el-button>
          </div>
        </el-form-item>
        <el-form-item label="Profile" prop="profile">
          <el-select v-model="addForm.profile" placeholder="请选择" style="width:47%" @change="changeGatewayForm">
            <el-option
              v-for="(item, index) in profile_options "
              :key="index"
              :label="`${item.profile_name}`"
              :value="index"
            />
          </el-select>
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
        <el-form-item label="网络编号" prop="nwk_num" style="width:47%">
          <div style="display: flex; align-items: center; gap: 5px;">
            <el-select v-model="addForm.nwk_num" placeholder="请选择" style="width:100%">
              <el-option
                v-for="item in nwk_num_options"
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
        <el-form-item label="GPS同步" prop="gps_enable" style="width:47%">
          <div style="display: flex; align-items: center; gap: 5px;">
            <el-select v-model="addForm.gps_enable" placeholder="请选择" style="width:100%">
              <el-option
                v-for="item in gps_enable_options"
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
        <el-form-item label="网关描述" prop="description" style="width:47%">
          <div style="display: flex; align-items: center; gap: 5px;">
            <el-input v-model="addForm.description" autocomplete="off" maxlength="64" />
            <el-button type="info" size="small" circle @click="showDescriptionTip">?</el-button>
          </div>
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
        <el-form-item label="" style="width:47%" v-if="addForm.rate_num > 1" />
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
    <el-dialog v-model="downlinkDialogForm" :before-close="closeDownlinkDialog" :title='"发送广播数据"'>
      <el-form ref="downlinkGatewayForm" :model="downlinkForm" :rules="downlinkRules" label-width="100px">
        <el-form-item label="网关ID" prop="gw_id">
          <el-input v-model="downlinkForm.gw_id" autocomplete="off" maxlength="16" :disabled="true" />
        </el-form-item>
        <el-form-item label="广播数据" prop="data">
          <div style="display: flex; align-items: center; gap: 5px; width: 100%;">
            <el-input v-model="downlinkForm.data" autocomplete="off" maxlength="70" />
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
    <el-dialog v-model="listBroadcastDialogForm" :before-close="closeListBroadcastDialog" :title='"广播消息"' width="75%">
      <el-button type="primary" @click="toBroadcast">查看详情</el-button>
      <el-table :data="listBroadcastTableData" :style="{'max-height': '582px'}" style="overflow-y:auto;" row-key="id">
        <el-table-column align="left" label="广播时间" min-width="80" prop="broadcast_time" :show-overflow-tooltip='true' />
        <el-table-column align="left" label="网关ID" min-width="80" prop="gw_id" :show-overflow-tooltip='true' />
        <el-table-column align="left" label="Cnt" min-width="40" prop="cnt" :show-overflow-tooltip='true' />
        <el-table-column align="left" label="数据长度" min-width="40" prop="len" :show-overflow-tooltip='true' />
        <el-table-column align="left" label="广播数据" min-width="80" prop="data" :show-overflow-tooltip='true' />
      </el-table>
    </el-dialog>
    <el-dialog v-model="aliveDetailDialogForm" title="心跳详情和扫频结果" width="min(1200px, 92vw)" class="alive-detail-dialog">
      <el-alert v-if="aliveDetail.parseError" :title="aliveDetail.parseError" type="warning" :closable="false" show-icon />
      <template v-else>
        <div class="alive-section-list">
          <div v-for="section in aliveDetail.sections" :key="section.title" class="alive-section">
            <div class="alive-section-title">{{ section.title }}</div>
            <el-descriptions :column="2" border size="small">
              <el-descriptions-item v-for="item in section.items" :key="item.label" :label="item.label">
                {{ item.value }}
              </el-descriptions-item>
            </el-descriptions>
          </div>
          <div v-if="aliveDetail.scanPoints.length" class="alive-section">
            <div class="alive-section-title">扫频频点明细</div>
            <el-table :data="aliveDetail.scanPoints" border size="small" max-height="360" class="scan-point-table">
              <el-table-column prop="frequency" label="频率" min-width="120" fixed="left" />
              <el-table-column
                v-for="column in aliveDetail.scanPointColumns"
                :key="column.prop"
                :prop="column.prop"
                :label="column.label"
                min-width="110"
              />
            </el-table>
          </div>
        </div>
      </template>
      <el-collapse class="alive-raw-collapse">
        <el-collapse-item title="原始数据" name="raw">
          <pre class="alive-raw-text">{{ aliveDetail.raw }}</pre>
        </el-collapse-item>
      </el-collapse>
    </el-dialog>
    <el-dialog v-model="scanDialogForm" :before-close="closeScanDialog" :title='"扫频"'>
      <el-form ref="scanModeForm" :model="scanForm" label-width="100px">
        <el-form-item label="扫频模式" prop="scan_mode" style="width:100%">
          <div style="display: flex; align-items: center; gap: 5px; width: 100%;">
            <el-select v-model="scanForm.scan_mode" placeholder="请选择" style="width:100%">
              <el-option
                v-for="item in scan_mode_options"
                :key="item.value"
                :label="item.label"
                :value="item.value"
              />
            </el-select>
          </div>
        </el-form-item>
        <el-form-item label="开始频率" prop="start_freq" style="width:100%">
          <el-input v-model="scanForm.start_freq" autocomplete="off" maxlength="16" />
        </el-form-item>
        <el-form-item label="结束频率" prop="end_freq" style="width:100%">
          <el-input v-model="scanForm.end_freq" autocomplete="off" maxlength="16" />
        </el-form-item>
      </el-form>
      <template #footer>
        <div class="dialog-footer">
          <el-button @click="closeScanDialog">取 消</el-button>
          <el-button type="primary" @click="enterScanDialog">确 定</el-button>
        </div>
      </template>
    </el-dialog>
    <el-dialog v-model="testDialogForm" :before-close="closeTestDialog" :title='"测试模式"'>
      <el-form ref="testModeForm" :model="testForm" label-width="100px">
        <el-select v-model="testForm.test_mode" placeholder="请选择" style="width:100%">
          <el-option
            v-for="item in test_mode_options"
            :key="item.value"
            :label="item.label"
            :value="item.value"
          />
        </el-select>
      </el-form>
      <template #footer>
        <div class="dialog-footer">
          <el-button @click="closeTestDialog">取 消</el-button>
          <el-button type="primary" @click="enterTestDialog">确 定</el-button>
        </div>
      </template>
    </el-dialog>
  </div>
</template>

<script>
export default {
  name: 'Gateway',
}
</script>

<script setup>
import {
  addGateway,
  deleteGateway,
  updateGateway,
  getGateway,
  getGatewayById,
  downlinkGateway,
  configGateway,
  exportGateway,
  templateGateway,
} from '@/api/gateway'
import { getBroadcast } from '@/api/broadcast'
import { getGatewayProfile } from '@/api/gatewayProfile'
import { getUserList } from '@/api/user'
import { useUserStore } from '@/pinia/modules/user'
import { toSQLLine } from '@/utils/stringFun'
import { buildFreqMajorOptions, buildFreqMinorOptions, getGatewayFrequency } from '@/utils/gatewayFrequency.mjs'
import { parseGatewayAliveDetail } from '@/utils/gatewayAliveDetail.mjs'
import { computed, ref } from 'vue'
import { ElMessage, ElMessageBox } from 'element-plus'
import router from '@/router'

const userStore = useUserStore()
const gateways = ref([])
const addForm = ref({
  gw_id: '',
  profile: '',
  dev_type: 1,
  freq_major: 1,
  freq_minor: 1,
  freq: 470300000,
  nwk_num: 1,
  tdd_num: 1,
  slot_cfg_value: '1111',
  gps_enable: 1,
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
  description: '',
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
const gps_enable_options = ref([
  { label: '关闭', value: 0 },
  { label: '打开', value: 1 },
])
const scan_mode_options = ref([
  { label: '62.5k', value: '0' },
  { label: '125k', value: '1' },
  { label: '250k', value: '2' },
  { label: '500k', value: '3' },
])
const test_mode_options = ref([
  { label: '单向测试', value: '1' },
  { label: '双向测试', value: '2' },
  { label: '入网测试', value: '3' },
  { label: '稳定测试', value: '4' },
])

const user_options = ref([])
const profile_options = ref([])

const type = ref('')
const addRules = ref({
  gw_id: [{ required: true, message: '请输入网关ID', trigger: 'blur' }],
})

const downlinkForm = ref({
  gw_id: '',
  dev_type: 1,
  data: ''
})
const downlinkRules = ref({
  data: [{ required: true, message: '请输入广播数据', trigger: 'blur' }]
})
const scanForm = ref({ gw_id: '', scan_mode: '3', start_freq: 470000000, end_freq: 510000000 })
const testForm = ref({ gw_id: '', test_mode: '1' })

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
  const table = await getGateway({ page: page.value, pageSize: pageSize.value, user_id: addForm.value.user_id, dev_type: 1, ...searchInfo.value })
  if (table.code === 0) {
    tableData.value = table.data.list
    total.value = table.data.total
    page.value = table.data.page
    pageSize.value = table.data.pageSize
  }

  const profileTable = await getGatewayProfile({ page: 1, pageSize: 999, user_id: addForm.value.user_id, dev_type: 1 })
  if (profileTable.code === 0) {
    profile_options.value = profileTable.data.list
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
  gateways.value = val
}

const onDelete = async() => {
  ElMessageBox.confirm('确定要删除?', '提示', {
    confirmButtonText: '确定',
    cancelButtonText: '取消',
    type: 'warning'
  })
    .then(async() => {
      const gw_ids = gateways.value.map(item => item.gw_id)
      const res = await deleteGateway({ gw_ids })
      if (res.code === 0) {
        ElMessage({
          type: 'success',
          message: res.msg
        })
        if (tableData.value.length === gw_ids.length && page.value > 1) {
          page.value--
        }
        getTableData()
      }
    })
}

// 弹窗相关
const addGatewayForm = ref(null)
const initAddForm = () => {
  addForm.value.gw_id = ''
  addForm.value.profile = ''
  addForm.value.dev_type = 1
  addForm.value.freq_major = 1
  addForm.value.freq_minor = 1
  addForm.value.freq = 470300000
  addForm.value.nwk_num = 1
  addForm.value.tdd_num = 1
  addForm.value.slot_cfg_value = '1111'
  addForm.value.gps_enable = 1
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
  addForm.value.description = ''
  addForm.value.edit = false
}

const addDialogTitle = ref('新增网关')
const addDialogForm = ref(false)
const openDialog = (key) => {
  switch (key) {
    case 'add':
      addDialogTitle.value = '新增网关'
      break
    case 'edit':
      addForm.value.edit = 'true'
      addDialogTitle.value = '编辑网关'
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
  const res = await getGatewayById({ gw_id: row.gw_id })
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
  addGatewayForm.value.validate(async valid => {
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
            const res = await addGateway(addForm.value)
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
            const res = await updateGateway(addForm.value)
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
  ElMessageBox.confirm('此操作将删除网关, 是否继续?', '提示', {
    confirmButtonText: '确定',
    cancelButtonText: '取消',
    type: 'warning'
  })
    .then(async() => {
      const res = await deleteGateway('{"gw_ids":["'+row.gw_id+'"]}')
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
  exportGateway(fileName, "1", tableData.value)
}

const templateFunc = (fileName) => {
  templateGateway(fileName, "1")
}

const loadGatewayForm = () => {
  getTableData()
}

const changeGatewayForm = (val) => {
  addForm.value.freq_major = profile_options.value[val].freq_major
  addForm.value.freq_minor = profile_options.value[val].freq_minor
  addForm.value.nwk_num = profile_options.value[val].nwk_num
  addForm.value.tdd_num = profile_options.value[val].tdd_num
  if (profile_options.value[val].slot_cfg == 'BCN+UP+DOWN') {
    addForm.value.slot_cfg_value = '1011'
  } else if (profile_options.value[val].slot_cfg == 'BCN+BRD+UP') {
    addForm.value.slot_cfg_value = '1110'
  } else if (profile_options.value[val].slot_cfg == 'BCN+BRD') {
    addForm.value.slot_cfg_value = '1100'
  } else if (profile_options.value[val].slot_cfg == 'BCN+UP') {
    addForm.value.slot_cfg_value = '1010'
  } else if (profile_options.value[val].slot_cfg == 'BCN+DOWN') {
    addForm.value.slot_cfg_value = '1001'
  } else if (profile_options.value[val].slot_cfg == 'BCN') {
    addForm.value.slot_cfg_value = '1000'
  } else {
    addForm.value.slot_cfg_value = '1111'
  }
  addForm.value.rate_num = profile_options.value[val].rate_num
  addForm.value.rate_mode1 = profile_options.value[val].rate_cfgs[0].rate_mode
  addForm.value.uplink_len1 = profile_options.value[val].rate_cfgs[0].uplink_len
  addForm.value.downlink_len1 = profile_options.value[val].rate_cfgs[0].downlink_len
  if (profile_options.value[val].rate_num > 1) {
    addForm.value.rate_mode2 = profile_options.value[val].rate_cfgs[1].rate_mode
    addForm.value.uplink_len2 = profile_options.value[val].rate_cfgs[1].uplink_len
    addForm.value.downlink_len2 = profile_options.value[val].rate_cfgs[1].downlink_len
  }
  if (profile_options.value[val].rate_num > 2) {
    addForm.value.rate_mode3 = profile_options.value[val].rate_cfgs[2].rate_mode
    addForm.value.uplink_len3 = profile_options.value[val].rate_cfgs[2].uplink_len
    addForm.value.downlink_len3 = profile_options.value[val].rate_cfgs[2].downlink_len
  }
  if (profile_options.value[val].rate_num > 3) {
    addForm.value.rate_mode4 = profile_options.value[val].rate_cfgs[3].rate_mode
    addForm.value.uplink_len4 = profile_options.value[val].rate_cfgs[3].uplink_len
    addForm.value.downlink_len4 = profile_options.value[val].rate_cfgs[3].downlink_len
  }
  changeFreq()
}

const changeFreq = () => {
  addForm.value.freq = getGatewayFrequency(addForm.value.freq_major, addForm.value.freq_minor)
}

const downlinkGatewayForm = ref(null)
const initDownlinkForm = () => {
  downlinkGatewayForm.value.resetFields()
  downlinkForm.value = {
    gw_id: '',
    dev_type: 1,
    data: ''
  }
}
const downlinkDialogForm = ref(false)
const downlinkFunc = async(row) => {
  downlinkForm.value.gw_id = row.gw_id
  downlinkDialogForm.value = true
}
const closeDownlinkDialog = () => {
  initDownlinkForm()
  downlinkDialogForm.value = false
}

const enterDownlinkDialog = async() => {
  downlinkGatewayForm.value.validate(async valid => {
    if (valid) {
      const res = await downlinkGateway(downlinkForm.value)
      if (res.code === 0) {
        ElMessage({
          type: 'success',
          message: '广播成功',
          showClose: true
        })
        closeDownlinkDialog()
      }
    }
  })
}

const configFunc = async(row) => {
  const res = await configGateway({ gw_id: row.gw_id })
  if (res.code === 0) {
    ElMessage({
      type: 'success',
      message: res.msg
    })
  }
}

const scanModeForm = ref(null)
const initScanForm = () => {
  scanModeForm.value.resetFields()
  scanForm.value = {
    gw_id: '',
    scan_mode: '3',
    start_freq: 470000000,
    end_freq: 510000000,
  }
}
const scanDialogForm = ref(false)
const scanFunc = async(row) => {
  scanDialogForm.value = true
  scanForm.value.gw_id = row.gw_id
}
const closeScanDialog = () => {
  initScanForm()
  scanDialogForm.value = false
}
const enterScanDialog = async() => {
  const res = await downlinkGateway('{"gw_id":"'+scanForm.value.gw_id+'", "dev_type":1, "scan_mode":"'+scanForm.value.scan_mode+'", "start_freq":'+scanForm.value.start_freq+', "end_freq":'+scanForm.value.end_freq+'}')
  if (res.code === 0) {
    ElMessage({
      type: 'success',
      message: '扫频触发成功!'
    })
    closeScanDialog()
    getTableData()
  }
}

const testModeForm = ref(null)
const initTestForm = () => {
  testModeForm.value.resetFields()
  testForm.value = {
    gw_id: '',
    test_mode: '1',
  }
}
const testDialogForm = ref(false)
const testFunc = async(row) => {
  if (row.test_mode === '0') {
    testDialogForm.value = true
    testForm.value.gw_id = row.gw_id
  } else {
    const res = await downlinkGateway('{"gw_id":"'+row.gw_id+'", "dev_type":1, "test_mode":"0"}')
    if (res.code === 0) {
      ElMessage({
        type: 'success',
        message: '操作成功!'
      })
      getTableData()
    }
  }
}
const closeTestDialog = () => {
  initTestForm()
  testDialogForm.value = false
}
const enterTestDialog = async() => {
  const res = await downlinkGateway('{"gw_id":"'+testForm.value.gw_id+'", "dev_type":1, "test_mode":"'+testForm.value.test_mode+'"}')
  if (res.code === 0) {
    ElMessage({
      type: 'success',
      message: '操作成功!'
    })
    closeTestDialog()
    getTableData()
  }
}

const listBroadcastTableData = ref([])
const listBroadcastDialogForm = ref(false)
const broadcastGwId = ref('')
const listBroadcastFunc = async(row) => {
  const today = new Date().toISOString().split('T')[0]
  const listBroadcastTable = await getBroadcast({ page: 1, pageSize: 50, gw_id: row.gw_id, start_date: today, end_date: today })
  if (listBroadcastTable.code === 0) {
    listBroadcastTableData.value = listBroadcastTable.data.list
  }
  listBroadcastDialogForm.value = true
  broadcastGwId.value = row.gw_id
}
const aliveDetailDialogForm = ref(false)
const aliveDetail = ref({ sections: [], scanPointColumns: [], scanPoints: [], raw: '', parseError: '' })
const showAliveDetailFunc = async(row) => {
  aliveDetail.value = parseGatewayAliveDetail(row.alive_detail)
  aliveDetailDialogForm.value = true
}
const closeListBroadcastDialog = () => {
  listBroadcastDialogForm.value = false
}

const toBroadcast = () => {
  const today = new Date().toISOString().split('T')[0]
  router.push({
    path:"/layout/frameManage/broadcast",
    query:{
        "page":1,
        "pageSize":50,
        "gw_id":broadcastGwId.value,
        "start_date":today,
        "end_date":today
    }
  })
}

const showGwIdTip = () => {
  ElMessage({
    title: '说明',
    message: '请输入16个16进制字符，例如：8C3F64C81C203000',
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

const showDescriptionTip = () => {
  ElMessage({
    title: '说明',
    message: '最多输入64个字符',
    type: 'info',
    showClose: true,
    duration: 3000
  })
}


const showDataTip = () => {
  ElMessage({
    title: '说明',
    message: '请输入偶数个16进制字符，最多输入70个字符',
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
.alive-section-list {
  max-height: 520px;
  overflow-y: auto;
}
.alive-section {
  margin-bottom: 16px;
}
.alive-section-title {
  margin-bottom: 8px;
  padding-left: 8px;
  border-left: 3px solid #409eff;
  color: #303133;
  font-weight: 600;
}
.alive-raw-collapse {
  margin-top: 4px;
}
.alive-raw-text {
  max-height: 220px;
  margin: 0;
  padding: 12px;
  overflow: auto;
  white-space: pre-wrap;
  word-break: break-all;
  background: #f5f7fa;
  border-radius: 4px;
  color: #606266;
}
.scan-point-table {
  width: 100%;
}

</style>
