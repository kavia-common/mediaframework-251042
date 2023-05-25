/**
* If not stated otherwise in this file or this component's LICENSE
* file the following copyright and licenses apply:
*
* Copyright 2023 RDK Management
*
* Licensed under the Apache License, Version 2.0 (the "License");
* you may not use this file except in compliance with the License.
* You may obtain a copy of the License at
*
* http://www.apache.org/licenses/LICENSE-2.0
*
* Unless required by applicable law or agreed to in writing, software
* distributed under the License is distributed on an "AS IS" BASIS,
* WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
* See the License for the specific language governing permissions and
* limitations under the License.
**/

#include <jansson.h>
#include <new>
#include <memory>
#include <iostream>

#include "rmfqamsrcpriv.h"
#include "mediaplayersink.h"
#include "AnyCasCASServiceImpl.h"
#include "libmediaplayer_utils.h"

namespace libmediaplayer
{

AnyCASInterface::AnyCASInterface(
        void* t_source,
        void* t_sink)
{
     TRACE1("[%s][%u] Enter\n", __FUNCTION__, __LINE__);

     m_source_element = reinterpret_cast<RMFMediaSourceBase*>(t_source);
     m_sink_element = reinterpret_cast<RMFMediaSinkBase*>(t_sink);

     TRACE1("[%s][%u] Exit\n", __FUNCTION__, __LINE__);
}

ICasFilterStatus AnyCASInterface::create(
                 uint16_t         t_pid,
                 ICasFilterParam& t_param,
                 ICasHandle**     t_pHandle)
{
    uint32_t filterId = 0;

    TRACE1("[%s][%u] Enter\n", __FUNCTION__, __LINE__);

    ICasFilterParam *filterParam = (ICasFilterParam *)malloc(sizeof(ICasFilterParam));
    filterParam->pos_size        = t_param.pos_size;
    filterParam->neg_size        = t_param.neg_size;
    for (int i = 0; i < FILTER_SIZE; i++)
    {
        filterParam->pos_mask[i]  = t_param.pos_mask[i];
        filterParam->pos_value[i] = t_param.pos_value[i];
        filterParam->neg_mask[i]  = t_param.neg_mask[i];
        filterParam->neg_value[i] = t_param.neg_value[i];
        TRACE1("[%s][%u] FilterParams[%d] pos_mask[%u] pos_value[%u] neg_mask[%u] neg_value[%u]\n",
                        __FUNCTION__, __LINE__, filterParam->pos_mask[i], filterParam->pos_value[i],
                        filterParam->neg_mask[i], filterParam->neg_value[i]);
    }
    filterParam->disableCRC     = t_param.disableCRC;
    filterParam->noPaddingBytes = t_param.noPaddingBytes;
    filterParam->mode           = t_param.mode;

    TRACE1("[%s][%u] FilterParams disableCRC[%u] noPaddingBytes[%u] mode[%d]\n", __FUNCTION__, __LINE__,
                     filterParam->disableCRC, filterParam->noPaddingBytes, filterParam->mode);

    m_source_element->getPrivateSourceImpl()->setFilter(t_pid, (char *)filterParam, &filterId);

    if(filterId != 0)
    {
        DEBUG("[%s][%u] Created filerId[%u]\n", __FUNCTION__, __LINE__, filterId);
        (*t_pHandle)->filterId = filterId;
    }
    else
    {
        ERROR("[%s][%u] Create filer failed\n", __FUNCTION__, __LINE__);
    }
    if(nullptr != filterParam)
    {
        free(filterParam);
        filterParam = nullptr;
    }
    TRACE1("[%s][%u] Exit\n", __FUNCTION__, __LINE__);
    return ICasFilterStatus_NoError;
}

ICasFilterStatus AnyCASInterface::start(ICasHandle* t_handle)
{
    uint32_t filterId = t_handle->filterId;

    TRACE1("[%s][%u] Enter\n", __FUNCTION__, __LINE__);

    m_source_element->getPrivateSourceImpl()->resumeFilter(filterId);

    DEBUG("[%s][%u] Started filerId[%u]\n", __FUNCTION__, __LINE__, filterId);

    TRACE1("[%s][%u] Exit\n", __FUNCTION__, __LINE__);

    return ICasFilterStatus_NoError;
}

ICasFilterStatus AnyCASInterface::setState(
                 bool        t_isRunning,
                 ICasHandle* t_handle)
{
    uint32_t filterId = t_handle->filterId;

    TRACE1("[%s][%u] Enter\n", __FUNCTION__, __LINE__);

    if(false == t_isRunning)
    {
       /* Pause the filter if the cas session state is not running */
       m_source_element->getPrivateSourceImpl()->pauseFilter(filterId);

       DEBUG("[%s][%u] Paused filerId[%u]\n", __FUNCTION__, __LINE__, filterId);
    }

    TRACE1("[%s][%u] Exit\n", __FUNCTION__, __LINE__);

    return ICasFilterStatus_NoError;
}

ICasFilterStatus AnyCASInterface::destroy(ICasHandle* t_handle)
{
    uint32_t filterId = t_handle->filterId;

    TRACE1("[%s][%u] Enter\n", __FUNCTION__, __LINE__);

    m_source_element->getPrivateSourceImpl()->releaseFilter(filterId);

    DEBUG("[%s][%u] Destroyed filerId[%u]\n", __FUNCTION__, __LINE__, filterId);

    TRACE1("[%s][%u] Exit\n", __FUNCTION__, __LINE__);

    return ICasFilterStatus_NoError;
}

uint32_t AnyCASInterface::setKeySlot(
         uint16_t             t_pid,
         std::vector<uint8_t> t_data)
{
    uint32_t          retVal = RMF_RESULT_FAILURE;
    MediaPlayerSink * sink = dynamic_cast <MediaPlayerSink *> (m_sink_element);
    char*             keyHandle = (char*)((t_data[0] << 24) | (t_data[1] << 16) | (t_data[2] << 8) | t_data[3]);

    TRACE1("[%s][%u] Enter\n", __FUNCTION__, __LINE__);

    if(nullptr != sink)
    {
        if(t_pid == sink->getVideoPid())
        {
            sink->setVideoKeySlot(keyHandle);
            retVal = RMF_RESULT_SUCCESS;
            INFO("[%s][%u] KeySlot for Video PID[%u] set\n", __FUNCTION__, __LINE__, t_pid);
        }
        else if (t_pid == sink->getAudioPid())
        {
            sink->setAudioKeySlot(keyHandle);
            retVal = RMF_RESULT_SUCCESS;
            INFO("[%s][%u] KeySlot for Audio PID[%u] set\n", __FUNCTION__, __LINE__, t_pid);
        }
        else
        {
            ERROR("[%s][%u] PID[%u] not used in pipeline\n", __FUNCTION__, __LINE__, t_pid);
        }
    }
    else
    {
        ERROR("[%s][%u] MediaPlayerSink instance invalid\n", __FUNCTION__, __LINE__);
    }

    TRACE1("[%s][%u] Exit status[%u]\n", __FUNCTION__, __LINE__, retVal);
    return retVal;
}

uint32_t AnyCASInterface::deleteKeySlot(uint16_t t_pid)
{
     uint32_t          retVal = RMF_RESULT_FAILURE;
     MediaPlayerSink * sink = dynamic_cast <MediaPlayerSink *> (m_sink_element);

     TRACE1("[%s][%u] Enter\n", __FUNCTION__, __LINE__);

     if(nullptr != sink)
     {
         if (t_pid == sink->getVideoPid())
         {
             sink->deleteVideoKeySlot();
             retVal = RMF_RESULT_SUCCESS;
             INFO("[%s][%u] Deleted keySlot for Video PID[%u]\n", __FUNCTION__, __LINE__, t_pid);
         }
         else if (t_pid == sink->getAudioPid())
         {
             sink->deleteAudioKeySlot();
             retVal = RMF_RESULT_SUCCESS;
             INFO("[%s][%u] Deleted keySlot for Audio PID[%u]\n", __FUNCTION__, __LINE__, t_pid);
         }
         else
         {
            ERROR("[%s][%u] PID[%u] not used in pipeline\n", __FUNCTION__, __LINE__, t_pid);
         }
     }
     else
     {
        ERROR("[%s][%u] MediaPlayerSink instance invalid\n", __FUNCTION__, __LINE__);
     }

     TRACE1("[%s][%u] Exit status[%u]\n", __FUNCTION__, __LINE__, retVal);
     return retVal;
}

void AnyCASInterface::unmuteAudio()
{
    MediaPlayerSink * sink = dynamic_cast <MediaPlayerSink *> (m_sink_element);

    TRACE1("[%s][%u] Enter\n", __FUNCTION__, __LINE__);

    if(nullptr != sink)
    {
        sink->setAudioMute(false);
        DEBUG("[%s][%u] Audio in mute\n", __FUNCTION__, __LINE__);
    }
    else
    {
        ERROR("[%s][%u] MediaPlayerSink instance invalid\n", __FUNCTION__, __LINE__);
    }
    TRACE1("[%s][%u] Exit\n", __FUNCTION__, __LINE__);
    return;
}

void AnyCASInterface::processEvent(
     notification_payload* t_payload,
     SourceAndSinkEvent_t& t_event)
{
    TRACE1("[%s][%u] Enter\n", __FUNCTION__, __LINE__);

    switch (t_payload->m_code)
    {
        case RMF_QAMSRC_EVENT_PAT_ACQUIRED:
        {
            t_event = PAT_ACQUIRED;
            INFO("[%s][%u] Received Event-RMF_QAMSRC_EVENT_PAT_ACQUIRED\n", __FUNCTION__, __LINE__);
            break;
        }

        case RMF_QAMSRC_EVENT_PMT_ACQUIRED:
        {
            t_event = PMT_ACQUIRED;
            INFO("[%s][%u] Received Event-RMF_QAMSRC_EVENT_PMT_ACQUIRED\n", __FUNCTION__, __LINE__);
            break;
        }

        case RMF_QAMSRC_EVENT_CAT_ACQUIRED:
        {
            t_event = CAT_ACQUIRED;
            INFO("[%s][%u] Received Event-RMF_QAMSRC_EVENT_CAT_ACQUIRED\n", __FUNCTION__, __LINE__);
            break;
        }

        case RMF_QAMSRC_EVENT_SECTION_ACQUIRED:
        {
            t_event = ECM_EMM_ACQUIRED;
            DEBUG("[%s][%u] Received Event-RMF_QAMSRC_EVENT_SECTION_ACQUIRED\n", __FUNCTION__, __LINE__);
            break;
        }

        case RMF_QAMSRC_EVENT_PAT_UPDATE:
        {
            t_event = PAT_UPDATED;
            INFO("[%s][%u] Received Event-RMF_QAMSRC_EVENT_PAT_UPDATE\n", __FUNCTION__, __LINE__);
            break;
        }

        case RMF_QAMSRC_EVENT_PMT_UPDATE:
        {
            t_event = PMT_UPDATED;
            INFO("[%s][%u] Received Event-RMF_QAMSRC_EVENT_PMT_UPDATE\n", __FUNCTION__, __LINE__);
            break;
        }

        case RMF_QAMSRC_EVENT_CAT_UPDATE:
        {
            t_event = CAT_UPDATED;
            INFO("[%s][%u] Received Event-RMF_QAMSRC_EVENT_CAT_UPDATE\n", __FUNCTION__, __LINE__);
            break;
        }

        default:
        {
            if(t_payload->m_title.compare("pmtUpdate") == 0)
            {
                t_event = STREAM_PID_CHANGED;
                INFO("[%s][%u] Received Sink Event-AV PIDS set in pipeline\n", __FUNCTION__, __LINE__);
            }
            else
            {
                ERROR("[%s][%u] Not handling Event[%d]\n", __FUNCTION__, __LINE__, t_payload->m_code);
            }
            break;
        }
    }

    TRACE1("[%s][%u] Exit event[%d]\n", __FUNCTION__, __LINE__, t_event);
    return;
}

uint32_t AnyCASInterface::getPATBuffer(std::vector<uint8_t>& t_buffer)
{
    uint32_t length = 0;

    TRACE1("[%s][%u] Enter\n", __FUNCTION__, __LINE__);

    m_source_element->getPrivateSourceImpl()->getPATBuffer(t_buffer, &length);

#ifdef ENABLE_SECTION_DATA_DUMP
        if(length != 0)
        {
            TRACE2("[%s][%u] Displaying PMT Section of length[%u]\n", __FUNCTION__, __LINE__, length);
            for(uint8_t idx : t_buffer)
            {
                TRACE2("[%s][%u] %x", __FUNCTION__, __LINE__, idx);
            }
        }
#endif /* ENABLE_SECTION_DATA_DUMP */

    TRACE1("[%s][%u] Exit length[%u]\n", __FUNCTION__, __LINE__, length);
    return length;
}

uint32_t AnyCASInterface::getPMTBuffer(std::vector<uint8_t>& t_buffer)
{
    uint32_t length = 0;

    TRACE1("[%s][%u] Enter\n", __FUNCTION__, __LINE__);

    m_source_element->getPrivateSourceImpl()->getPMTBuffer(t_buffer, &length);

#ifdef ENABLE_SECTION_DATA_DUMP
        if(length != 0)
        {
            TRACE2("[%s][%u] Displaying PMT Section of length[%u]\n", __FUNCTION__, __LINE__, length);
            for(uint8_t idx : t_buffer)
            {
                TRACE2("[%s][%u] %x", __FUNCTION__, __LINE__, idx);
            }
        }
#endif /* ENABLE_SECTION_DATA_DUMP */

    TRACE1("[%s][%u] Exit length[%u]\n", __FUNCTION__, __LINE__, length);
    return length;
}

uint32_t AnyCASInterface::getCATBuffer(std::vector<uint8_t>& t_buffer)
{
    uint32_t length = 0;

    TRACE1("[%s][%u] Enter\n", __FUNCTION__, __LINE__);

    m_source_element->getPrivateSourceImpl()->getCATBuffer(t_buffer, &length);

#ifdef ENABLE_SECTION_DATA_DUMP
        if(length != 0)
        {
            TRACE2("[%s][%u] Displaying CAT Section of length[%u]\n", __FUNCTION__, __LINE__, length);
            for(uint8_t idx : t_buffer)
            {
                TRACE2("[%s][%u] %x", __FUNCTION__, __LINE__, idx);
            }
        }
#endif /* ENABLE_SECTION_DATA_DUMP */

    TRACE1("[%s][%u] Exit length[%u]\n", __FUNCTION__, __LINE__, length);
    return length;
}

uint32_t AnyCASInterface::getSectionData(
         uint32_t*             t_filterId,
         std::vector<uint8_t>& t_sectionData)
{
    uint32_t length = 0;

    TRACE1("[%s][%u] Enter\n", __FUNCTION__, __LINE__);

    m_source_element->getPrivateSourceImpl()->getSectionData(t_filterId, t_sectionData, &length);

#ifdef ENABLE_SECTION_DATA_DUMP
    if(length != 0)
    {
        TRACE2("[%s][%u] Displaying Section data of filterId[%u] length[%u]\n",
                            __FUNCTION__, __LINE__, t_filterId, length);
        for(uint8_t idx : t_sectionData)
        {
            TRACE2("[%s][%u] %x", __FUNCTION__, __LINE__, idx);
        }
    }
#endif /* ENABLE_SECTION_DATA_DUMP */

    TRACE1("[%s][%u] Exit length[%u]\n", __FUNCTION__, __LINE__, length);
    return length;
}

void AnyCASInterface::getActivePids(ActivePIDs& t_pids)
{
    int               pid = -1;
    MediaPlayerSink * sink = dynamic_cast <MediaPlayerSink *> (m_sink_element);

    TRACE1("[%s][%u] Enter\n", __FUNCTION__, __LINE__);

    if(nullptr != sink)
    {
        pid = sink->getVideoPid();
        if (pid != -1)
        {
            t_pids.video = pid;
            DEBUG("[%s][%u] getVideoPid success PID[%d]\n", __FUNCTION__, __LINE__, pid);
        }
        else
        {
            ERROR("[%s][%u] Invalid Video pid\n", __FUNCTION__, __LINE__);
        }

        pid = sink->getAudioPid();
        if (pid != -1)
        {
            t_pids.audio = pid;
            DEBUG("[%s][%u] getAudioPid success PID[%d]\n", __FUNCTION__, __LINE__, pid);
        }
        else
        {
            ERROR("[%s][%u] Invalid Audio pid\n", __FUNCTION__, __LINE__);
        }
    }
    else
    {
        ERROR("[%s][%u] MediaPlayerSink instance invalid\n", __FUNCTION__, __LINE__);
    }

    TRACE1("[%s][%u] Exit\n", __FUNCTION__, __LINE__);
    return;
}

AnyCASListener::AnyCASListener(
    event_callback t_casDataCB,
    event_callback t_errorStatusCB,
    void*          t_userData)
{
    TRACE1("[%s][%u] Enter\n", __FUNCTION__, __LINE__);

    m_casDataCB = t_casDataCB;
    m_errorStatusCB = t_errorStatusCB;
    m_userData = t_userData;

    if(nullptr == m_casDataCB)
    {
        WARNING("[%s][%u] m_casDataCB is NULL\n", __FUNCTION__, __LINE__);
    }

    if(nullptr == m_errorStatusCB)
    {
        WARNING("[%s][%u] m_errorStatusCB is NULL\n", __FUNCTION__, __LINE__);
    }

    if(nullptr == m_userData)
    {
        WARNING("[%s][%u] m_userData is NULL\n", __FUNCTION__, __LINE__);
    }

    TRACE1("[%s][%u] Exit\n", __FUNCTION__, __LINE__);
}

void AnyCASListener::informStatus(const CASStatus& t_status)
{
    TRACE1("[%s][%] Enter\n", __FUNCTION__, __LINE__);

    DEBUG("[%s][%u] Inform Status back to Source = %d\n", __FUNCTION__, __LINE__, t_status);

    std::lock_guard<std::mutex> guard(m_listnerMutex);

    if(nullptr != m_errorStatusCB)
    {
        notification_payload* payload = new notification_payload("", static_cast <long long>(t_status),"", "");
        if(nullptr != payload)
        {
            m_errorStatusCB(payload, m_userData);
            delete payload;
        }
        else
        {
            ERROR("[%s][%u] Failed to allocate memory for payload\n", __FUNCTION__, __LINE__);
        }
    }
    else
    {
        ERROR("[%s][%u] m_errorStatusCB not available\n", __FUNCTION__, __LINE__);
    }

    TRACE1("[%s][%u] Exit\n", __FUNCTION__, __LINE__);
    return;
}

void AnyCASListener::casPublicData(const std::vector<uint8_t>& t_data)
{
    std::string casData;

    TRACE1("[%s][%u] Enter\n", __FUNCTION__, __LINE__);

    casData.assign(t_data.begin(), t_data.end());
    DEBUG("[%s][%u] Sending CAS data[%s]\n", __FUNCTION__, __LINE__, casData.c_str());

    std::lock_guard<std::mutex> guard(m_listnerMutex);

    if(nullptr != m_casDataCB)
    {
        notification_payload* payload = new notification_payload("", 0, "", casData);
        if(nullptr != payload)
        {
            m_casDataCB(payload, m_userData);
            delete payload;
        }
        else
        {
            ERROR("[%s][%u] Failed to allocate memory for payload\n", __FUNCTION__, __LINE__);
        }
    }
    else
    {
        ERROR("[%s][%u] m_casDataCB not available\n", __FUNCTION__, __LINE__);
    }

    TRACE1("[%s][%u] Exit\n", __FUNCTION__, __LINE__);
    return;
}

void AnyCASListener::setListeners(
     event_callback t_casDataCB,
     event_callback t_errorStatusCB,
     void*          t_userData)
{
    TRACE1("[%s][%u] Enter\n", __FUNCTION__, __LINE__);

    /* Locking before changing the callbacks to avoid anycas from calling the old callback */
    std::lock_guard<std::mutex> guard(m_listnerMutex);

    m_casDataCB = t_casDataCB;
    m_errorStatusCB = t_errorStatusCB;
    m_userData = t_userData;

    TRACE1("[%s][%u] Exit\n", __FUNCTION__, __LINE__);
    return;
}

/* Need to redeclare static variables of class to keep compiler happy!  */
std::weak_ptr<AnyCasCASServiceImpl> AnyCasCASServiceImpl::m_casManagementSession;

AnyCasCASServiceImpl::AnyCasCASServiceImpl(const std::string t_serviceDescriptor) :
         CASService(t_serviceDescriptor),
         m_env("", CAS_USAGE_NULL, CAS_USAGE_MANAGEMENT_NONE, ""),
         m_casManager(nullptr),
         m_casHelper(nullptr),
         m_casListeners(nullptr),
         m_casInterfaces(nullptr),
         m_isCasServiceStarted(false),
         m_casOcdmId(""),
         m_psiStatus(0)
{
    TRACE1("[%s][%u] Entered\n", __FUNCTION__, __LINE__);

    parseSessionEnvironment(t_serviceDescriptor);
    m_serviceUri = m_env.getPlayUri(); //Storing the proper service URI in CASService data member

    TRACE1("[%s][%u] Exit\n", __FUNCTION__, __LINE__);
}

AnyCasCASServiceImpl::~AnyCasCASServiceImpl()
{
    TRACE1("[%s][%u] Entered\n", __FUNCTION__, __LINE__);

    delete m_casInterfaces;
    delete m_casListeners;
    m_casHelper.reset();
    m_casManager.reset();
    if (isManagementInstance())
    {
        m_casManagementSession.reset();
    }
    m_psiStatus = 0;

    TRACE1("[%s][%u] Exit\n", __FUNCTION__, __LINE__);
}

bool AnyCasCASServiceImpl::initializeCasService(
     void* t_source,
     void* t_sink)
{
    bool retVal = false;

    TRACE1("[%s][%u] Entered\n", __FUNCTION__, __LINE__);

    DEBUG("[%s][%u] CASService initialise started\n", __FUNCTION__, __LINE__);

    if((nullptr != t_source) && (nullptr != t_sink))
    {
        /* Creating the CAS Interface, doing only if source and sink was created */
        m_casInterfaces = new(std::nothrow) AnyCASInterface(t_source, t_sink);
        if (m_casInterfaces != nullptr)
        {
            retVal = true;
            DEBUG("[%s][%u]Created AnyCASInterface instance[0x%x]\n", __FUNCTION__, __LINE__, m_casInterfaces);
        }
        else
        {
            ERROR("[%s][%u] Failed to create AnyCASInterface instance\n", __FUNCTION__, __LINE__);
        }
    }

    if((nullptr == t_source) && (nullptr == t_sink))
    {
        /*
         * Since source and sink are not specified, create an instance without them.
         * Some CAS solutions may use such an instance for management purposes. Such instances
         * will not do any PSI processing. If a CAS instance is to be created with a source
         * and a sink, it should be done only after PAT & PMT have been acquired.
         */
        INFO("[%s][%u] Creating a instance without a tuner [%d]\n", __FUNCTION__, __LINE__, m_env.getUsageManagement());

        retVal = create(nullptr);

        if(true == retVal)
        {
            m_isCasServiceStarted = true;
            DEBUG("[%s][%u] CAS service started for tunerless instance[%u]\n", __FUNCTION__, __LINE__, m_isCasServiceStarted);
        }
        else
        {
            ERROR("[%s][%u] Failed to create tunerless instance[%d]\n", __FUNCTION__, __LINE__, m_env.getUsageManagement());
        }
    }

    TRACE1("[%s][%u] Exit status[%u]\n", __FUNCTION__, __LINE__, retVal);
    return retVal;
}

bool AnyCasCASServiceImpl::startCasService()
{
    TRACE1("[%s][%u] Entered\n", __FUNCTION__, __LINE__);

    DEBUG("[%s][%u] Starting CAS service\n", __FUNCTION__, __LINE__);

    TRACE1("[%s][%u] Exit \n", __FUNCTION__, __LINE__);
    return true;
}

bool AnyCasCASServiceImpl::stopCasService()
{
     std::vector<uint16_t> startPids;
     std::vector<uint16_t> stopPids;
     ActivePIDs            pids;
     bool                  retVal = false;

    TRACE1("[%s][%u] Entered\n", __FUNCTION__, __LINE__);

    do
    {
        std::lock_guard<std::mutex> guard(m_anyCasMutex);

        DEBUG("[%s][%u] Stopping CAS service\n", __FUNCTION__, __LINE__);

        if (nullptr != m_casInterfaces)
        {
            m_casInterfaces->getActivePids(pids);
            if (pids.video != INVALID_PID)
            {
                stopPids.push_back(pids.video);
            }
            if (pids.audio != INVALID_PID)
            {
                stopPids.push_back(pids.audio);
            }
        }

        if (false == stopPids.empty())
        {
            retVal = startStopDecrypt(startPids, stopPids);
            if (true == retVal)
            {
                m_activePids.audio = INVALID_PID;
                m_activePids.video = INVALID_PID;
            }
        }
        else if (isManagementInstance())
        {
            /*
             * For NO_TUNE management session the interface will be null
             * For NO_PSI and FULL management session the interface may not be null
             * also no pids would have been started.
             */
            retVal = true;
        }
        else
        {
            WARNING("[%s][%u] Failed to get pids to stop\n", __FUNCTION__, __LINE__);
        }

        if (true == retVal)
        {
            m_isCasServiceStarted = false;
            DEBUG("[%s][%u] CAS service stopped [%u]\n", __FUNCTION__, __LINE__, m_isCasServiceStarted);
        }
        else
        {
            ERROR("[%s][%u] Failed to stop CAS service\n", __FUNCTION__, __LINE__);
        }
    }while(false);

    TRACE1("[%s][%u] Exit status[%u]\n", __FUNCTION__, __LINE__, retVal);
    return retVal;
}

void AnyCasCASServiceImpl::processEvent(notification_payload* t_payload)
{
    std::vector<uint16_t> startPids;
    std::vector<uint16_t> stopPids;

    SourceAndSinkEvent_t event = EVENT_NONE;

    TRACE1("[%s][%u] Entered\n", __FUNCTION__, __LINE__);

    do
    {
        if(nullptr == t_payload)
        {
            ERROR("[%s][%u] Received invalid payload\n", __FUNCTION__, __LINE__);
            break;
        }

        m_casInterfaces->processEvent(t_payload, event);

        DEBUG("[%s][%u] Event to process[%d]\n", __FUNCTION__, __LINE__, event);

        /* Locking to synchronize between DVB stack and player thread */
        std::lock_guard<std::mutex> guard(m_anyCasMutex);

        switch(event)
        {
            case PAT_ACQUIRED:
            case PMT_ACQUIRED:
            {
                m_psiStatus |= event;
                DEBUG("[%s][%u] PAT/PMT acquired PSIStatus[%d]\n", __FUNCTION__, __LINE__, m_psiStatus);
                break;
            }

            case STREAM_PID_CHANGED:
            {
                DEBUG("[%s][%u] AV pids set in pipeline PSIStatus[%d]\n", __FUNCTION__, __LINE__, m_psiStatus);

                /*
                 * 1) Starting CAS session if PAT and PMT is available since CAT is not required for tuning
                 * 2) CASHelper::startStopDecrypt() can be called only after the PIDs are set in the
                 *    pipeline by sink because only after the pid channel is ready the descrambler can be
                 *    attached with the corresponding PID. So need to wait until the PIDs are set in pipeline.
                 */
                if(false == m_isCasServiceStarted)
                {
                    DEBUG("[%s][%u] PSIStatus[%d], Ready to start session\n", __FUNCTION__, __LINE__, m_psiStatus);
                    if(true == psiReady())
                    {
                        m_isCasServiceStarted = true;
                        DEBUG("[%s][%u] CAS service started [%u]\n", __FUNCTION__, __LINE__, m_isCasServiceStarted);
                    }
                }
                else
                {
                    INFO("[%s][%u] Received PMT update\n", __FUNCTION__, __LINE__);

                    ActivePIDs            pids;
                    std::vector<uint16_t> startPids;
                    std::vector<uint16_t> stopPids;

                    m_casInterfaces->getActivePids(pids);

                    /*
                     * If we are here, then some video and audio PIDs are already being descrambled.
                     * Since the stream PIDs in the pipeline got changed we need to stop the inactive
                     * pids and start descrambling the new PIDs.
                     */
                    if ((pids.video != INVALID_PID) && (pids.video != m_activePids.video))
                    {
                        startPids.push_back(pids.video);
                        stopPids.push_back(m_activePids.video);
                    }
                    if ((pids.audio != INVALID_PID) && (pids.audio != m_activePids.audio))
                    {
                        startPids.push_back(pids.audio);
                        stopPids.push_back(m_activePids.audio);
                    }

                    /* Need to call startStopDecrypt() if there are PIDS to stop OR start */
                    if ((false == startPids.empty()) || (false == stopPids.empty()))
                    {
                        if(false == startStopDecrypt(startPids, stopPids))
                        {
                            ERROR("[%s][%u] startStopDecrypt Failed\n", __FUNCTION__, __LINE__);
                        }
#ifdef ENABLE_SECTION_DATA_DUMP
                        for(uint16_t pid : startPids)
                        {
                            TRACE2("[%s][%u] Started PID[0x%x]\n", __FUNCTION__, __LINE__, pid);
                        }
                        for(uint16_t pid : stopPids)
                        {
                            TRACE2("[%s][%u] Stopped PID[0x%x]\n", __FUNCTION__, __LINE__, pid);
                        }
#endif /* ENABLE_SECTION_DATA_DUMP */
                    }
                }

                break;
            }

            case CAT_ACQUIRED:
            {
                m_psiStatus |= event;
                /*
                 * If CAT is acquired after PAT and PMT and the CAS service is also started then CAT table
                 * is provided to CAS through updatePSI (delayed CAT).
                 * If CAT is acquired before PAT or PMT is available then the CAT table will be provided to
                 * CAS along with startStopDecrypt().
                 */
                DEBUG("[%s][%u] CAT acquired PSIStatus[%d]\n", __FUNCTION__, __LINE__, m_psiStatus);

                sendPSIUpdate(event);
                break;
            }

            case ECM_EMM_ACQUIRED:
            {
                DEBUG("[%s][%u] Received ECM or EMM \n", __FUNCTION__, __LINE__);
                processSectionData();
                break;
            }

            case PAT_UPDATED:
            case PMT_UPDATED:
            case CAT_UPDATED:
            {
                INFO("[%s][%u] Received PSI update\n", __FUNCTION__, __LINE__);
                sendPSIUpdate(event);
                break;
            }

            case EVENT_NONE:
            default:
            {
                break;
            }
        }

        DEBUG("[%s][%u] Processed Event[%d]\n", __FUNCTION__, __LINE__, event);
    }while(false);

    TRACE1("[%s][%u] Exit\n", __FUNCTION__, __LINE__);
    return;
}

void AnyCasCASServiceImpl::registerCallbacks(
     event_callback t_casDataCB,
     event_callback t_errorStatusCB,
     void*          t_userData)
{
    TRACE1("[%s][%u] Enter\n", __FUNCTION__, __LINE__);

    /* Create only if not created already */
    if (nullptr == m_casListeners)
    {
        m_casListeners =  new(std::nothrow)AnyCASListener(t_casDataCB, t_errorStatusCB, t_userData);
        if (nullptr == m_casListeners)
        {
            ERROR("[%s][%u] Failed to create AnyCASListener instance\n", __FUNCTION__, __LINE__);
        }
        else
        {
            DEBUG("[%s][%u] Created AnyCASListener instance[0x%x]\n", __FUNCTION__, __LINE__, m_casListeners);

            /* Register listener for management sessions that do not need PSI or tuner */
            if (isNoPSIOrNoTuneManagementSession())
            {
                 m_casHelper->registerStatusInformant(m_casListeners);
                 m_casHelper->registerDataListener(m_casListeners);
            }
        }
    }
    else
    {
        /* This is required when the calbacks are set to nullptr while stoping the CAS service */
        m_casListeners->setListeners(t_casDataCB, t_errorStatusCB, t_userData);
    }

    TRACE1("[%s][%u] Exit\n", __FUNCTION__, __LINE__);
    return;
}

void AnyCasCASServiceImpl::sendCASData(const std::string& t_data)
{
    json_error_t         error;
    std::vector<uint8_t> payload;

    TRACE1("[%s][%u] Enter\n", __FUNCTION__, __LINE__);

    json_t *root = json_loads(t_data.c_str(), 0, &error);

    if (root)
    {
        std::string strPayload = json_string_value(json_object_get(root, "payload"));

        DEBUG("[%s][%u] Payload[%s]\n", __FUNCTION__, __LINE__, strPayload.c_str());

        payload.assign(strPayload.begin(), strPayload.end());
        if(m_casHelper)
        {
            m_casHelper->sendData(payload);
        }
        else
        {
            ERROR("[%s][%u] No active Session - Invalid Operation\n", __FUNCTION__, __LINE__);
        }
        json_decref(root);
    }
    else
    {
        ERROR("[%s][%u] json error on line %d: %s\n", __FUNCTION__, __LINE__, error.line, error.text);
    }
    TRACE1("[%s][%u] Exit\n", __FUNCTION__, __LINE__);
    return;
}

bool AnyCasCASServiceImpl::psiReady()
{
    PSIInfo               psiInfo;
    std::vector<uint16_t> startPids;
    std::vector<uint16_t> stopPids;
    ActivePIDs            pids;
    bool                  retVal = false;

    TRACE1("[%s][%u] Enter\n", __FUNCTION__, __LINE__);

    do
    {
        if( m_casInterfaces->getPATBuffer(psiInfo.pat) <= 0)
        {
            ERROR("[%s][%u] Failed to get PAT buffer\n", __FUNCTION__, __LINE__);
            break;
        }
        else if( m_casInterfaces->getPMTBuffer(psiInfo.pmt) <= 0)
        {
            ERROR("[%s][%u] Failed to get PMT buffer\n", __FUNCTION__, __LINE__);
            break;
        }
        else if (m_psiStatus & CAT_ACQUIRED)
        {
            if(m_casInterfaces->getCATBuffer(psiInfo.cat) <= 0)
            {
                ERROR("[%s][%u] Failed to get CAT buffer\n", __FUNCTION__, __LINE__);
                break;
            }
            else
            {
                INFO("[%s][%u] get PAT/PMT/CAT buffer Success\n", __FUNCTION__, __LINE__);
            }
        }
        else
        {
            INFO("[%s][%u] get PAT/PMT buffer Success\n", __FUNCTION__, __LINE__);
        }

        if(false == create(&psiInfo))
        {
            ERROR("[%s][%u] Failed to create CAS Manager/Helper\n", __FUNCTION__, __LINE__);
            break;
        }
        DEBUG("[%s][%u] CAS manager/helper cearted\n", __FUNCTION__, __LINE__);


        m_casInterfaces->getActivePids(pids);
        if (pids.video != INVALID_PID)
        {
            startPids.push_back(pids.video);
        }
        if (pids.audio != INVALID_PID)
        {
            startPids.push_back(pids.audio);
        }

        if (false == startPids.empty())
        {
            if(false == startStopDecrypt(startPids, stopPids))
            {
                ERROR("[%s][%u] startStopDecrypt Failed\n", __FUNCTION__, __LINE__);
                break;
            }
            retVal = true;

#ifdef ENABLE_SECTION_DATA_DUMP
            for(uint16_t pid : startPids)
            {
                TRACE2("[%s][%u] Started PID[0x%x]\n", __FUNCTION__, __LINE__, pid);
            }
#endif /* ENABLE_SECTION_DATA_DUMP */
        }
    }while(false);

    TRACE1("[%s][%u] Exit status[%u]\n", __FUNCTION__, __LINE__, retVal);
    return retVal;
}

bool AnyCasCASServiceImpl::create(PSIInfo* t_psiInfo)
{
    bool retVal = false;

    TRACE1("[%s][%u] Enter\n", __FUNCTION__, __LINE__);

    do
    {
        /* Avoiding the creation of more than one management session */
        if ((true == isManagementInstance()) && (nullptr != m_casManagementSession.lock()))
        {
            WARNING("[%s][%u] A management session is already active - Not creating\n", __FUNCTION__, __LINE__);
            break;
        }

        m_casManager = CASManager::createInstance(m_casInterfaces, m_casInterfaces);
        if (nullptr == m_casManager)
        {
            ERROR("[%s][%u] Failed to create AnyCas CasManager\n", __FUNCTION__, __LINE__);
            break;
        }

        DEBUG("[%s][%u] Created AnyCas CasManager[0x%x]\n", __FUNCTION__, __LINE__, m_casManager);

        if(t_psiInfo == nullptr)
        {
            m_casHelper = m_casManager->createHelper(m_casOcdmId, m_env);
        }
        else
        {
            m_casHelper = m_casManager->createHelper(t_psiInfo->pat, t_psiInfo->pmt, t_psiInfo->cat, m_env);
        }

        if (nullptr == m_casHelper)
        {
            ERROR("[%s][%u] Failed to create AnyCas CasHelper\n", __FUNCTION__, __LINE__);
            break;
        }
        DEBUG("[%s][%u] Created AnyCas CasHelper[0x%x]\n", __FUNCTION__, __LINE__, m_casHelper);

        if (isManagementInstance())
        {
            m_casManagementSession = shared_from_this();
        }
        retVal = true;

    }while(false);

    TRACE1("[%s][%u] Exit status[%u]\n", __FUNCTION__, __LINE__, retVal);

    return retVal;
}

bool AnyCasCASServiceImpl::startStopDecrypt(
     const std::vector<uint16_t>& t_startPids,
     const std::vector<uint16_t>& t_stopPids)
{
    bool retVal = false;

    TRACE1("[%s][%u] Enter\n", __FUNCTION__, __LINE__);

    do
    {
        if (nullptr == m_casHelper)
        {
            ERROR("[%s][%u] CAS Helper is not available\n",__FUNCTION__, __LINE__);
            break;
        }

        if ((nullptr != m_casListeners) && (false == m_isCasServiceStarted))
        {
             m_casHelper->registerStatusInformant(m_casListeners);
             m_casHelper->registerDataListener(m_casListeners);
        }

        CASHelper::CASStartStatus status = m_casHelper->startStopDecrypt(t_startPids, t_stopPids);

        switch(status)
        {
            case CASHelper::CASStartStatus::OK:
            {
                INFO("[%s][%u] Everything created and CAS Started, no need to wait for status\n", __FUNCTION__, __LINE__);
                retVal = true;
                break;
            }
            case CASHelper::CASStartStatus::WAIT:
            {
                WARNING("[%s][%u] Everything created but CAS has not started yet\n", __FUNCTION__, __LINE__);
                retVal = true;
                break;
            }
            case CASHelper::CASStartStatus::ERROR:
            {
                ERROR("[%s][%u] CAS Start is Failed\n", __FUNCTION__, __LINE__);
                break;
            }
            default:
            {
                ERROR("[%s][%u] Invalid CAS start status[%u]\n", __FUNCTION__, __LINE__, retVal);
                break;
            }
        }
    }while(false);

    if (true == retVal)
    {
        m_casInterfaces->getActivePids(m_activePids);
        DEBUG("[%s][%u] Active Video[0x%x] Audio[0x%x]\n", __FUNCTION__, __LINE__,
                            m_activePids.video, m_activePids.audio);
    }

    TRACE1("[%s][%u] Exit status[%u]\n", __FUNCTION__, __LINE__, retVal);
    return retVal;
 }

bool AnyCasCASServiceImpl::parseSessionEnvironment(const std::string& t_params)
{
    /* Do the json parsing here.*/
    json_error_t       error;
    CASUsageMode       mode_val;
    CASUsageManagement manage_val;
    std::string        initData;
    TRACE1("[%s][%u] Enter\n", __FUNCTION__, __LINE__);

    json_t *root = json_loads(t_params.c_str(), 0, &error);
    if (!root)
    {
        ERROR("[%s][%u] json error on line %d: %s\n", __FUNCTION__, __LINE__, error.line, error.text);
        return false;
    }

    std::string mediaUrl = json_string_value(json_object_get(root, "mediaurl"));
    std::string mode = json_string_value(json_object_get(root, "mode"));
    std::string manage = json_string_value(json_object_get(root, "manage"));

    // Only for CAS Management Session casinitdata and casocdmid are mandatory
    if((mode == "MODE_NONE") &&
        (manage == "MANAGE_FULL" || manage == "MANAGE_NO_PSI" || manage == "MANAGE_NO_TUNER"))
    {
        initData = json_string_value(json_object_get(root, "casinitdata"));
        m_casOcdmId = json_string_value(json_object_get(root, "casocdmid"));
        DEBUG("[%s][%u] Env data initData[%s] m_casOcdmId[%s]\n",
                             __FUNCTION__, __LINE__, initData.c_str(), m_casOcdmId.c_str());
    } 

    if (mode == "MODE_NONE")
    {
        mode_val = CAS_USAGE_NULL;
    }
    else if (mode == "MODE_LIVE")
    {
        mode_val = CAS_USAGE_LIVE;
    }
    else if (mode == "MODE_RECORD")
    {
        mode_val = CAS_USAGE_RECORDING;
    }
    else if (mode == "MODE_PLAYBACK")
    {
        mode_val = CAS_USAGE_PLAYBACK;
    }
    else
    {
        ERROR("Invalid usage mode\n");
    }

    if (manage == "MANAGE_NONE")
    {
        manage_val = CAS_USAGE_MANAGEMENT_NONE;
    }
    else if (manage == "MANAGE_FULL")
    {
        manage_val = CAS_USAGE_MANAGEMENT_FULL;
    }
    else if (manage == "MANAGE_NO_PSI")
    {
        manage_val = CAS_USAGE_MANAGEMENT_NO_PSI;
    }
    else if (manage == "MANAGE_NO_TUNER")
    {
        manage_val = CAS_USAGE_MANAGEMENT_NO_TUNE;
    }
    else
    {
        ERROR("[%s][%u] Invalid usage management\n", __FUNCTION__, __LINE__);
    }
    DEBUG("[%s][%u] Env data mode[%d] management[%d] uri[%s] \n",
                             __FUNCTION__, __LINE__, mode_val, manage_val,
                             mediaUrl.c_str());

    /* Store the parsed value in to the m_env data member */
    m_env.setPlayUri(mediaUrl);
    m_env.setInitData(initData);
    m_env.setUsage(mode_val);
    m_env.setUsageManagement(manage_val);

    json_decref(root);

    TRACE1("[%s][%u] Exit\n", __FUNCTION__, __LINE__);
    return true;
}

void AnyCasCASServiceImpl::processSectionData()
{
    uint32_t             filterId = 0;
    std::vector<uint8_t> sectionData;
    uint32_t             length = 0;

    TRACE1("[%s][%u] Enter\n", __FUNCTION__, __LINE__);

    if ((true == m_isCasServiceStarted) && (nullptr != m_casInterfaces))
    {
        length = m_casInterfaces->getSectionData(&filterId, sectionData);
        if(length > 0)
        {
            DEBUG("[%s][%u] Received ECM or EMM on filterId[%u] length[%u]\n", __FUNCTION__, __LINE__, filterId, length);
            m_casManager->processData(filterId, sectionData);
        }
    }

    TRACE1("[%s][%u] Exit\n", __FUNCTION__, __LINE__);
    return;
}

void AnyCasCASServiceImpl::sendPSIUpdate(SourceAndSinkEvent_t t_table)
{
    PSIInfo  psiInfo;
    uint32_t length = 0;

    TRACE1("[%s][%u] Enter\n", __FUNCTION__, __LINE__);

    do
    {
        /* If CAS service is not started then do not send PSI update to CAS */
        if ((false == m_isCasServiceStarted) || (nullptr == m_casInterfaces))
        {
            WARNING("[%s][%u] CAS Service not started or m_casInterfaces is null, cannot send PSI update for table[%d]\n",
                            __FUNCTION__, __LINE__, t_table);
            break;
        }

        if (t_table == PAT_UPDATED)
        {
            length = m_casInterfaces->getPATBuffer(psiInfo.pat);
        }
        else if (t_table == PMT_UPDATED)
        {
            length = m_casInterfaces->getPMTBuffer(psiInfo.pmt);
        }
        else if ((t_table == CAT_UPDATED) || (t_table == CAT_ACQUIRED))
        {
            length = m_casInterfaces->getCATBuffer(psiInfo.cat);
        }
        else
        {
            ERROR("[%s][%u] Requested table is not supported\n", __FUNCTION__, __LINE__);
        }

        if(length != 0)
        {
            m_casHelper->updatePSI(psiInfo.pat, psiInfo.pmt, psiInfo.cat);
            DEBUG("[%s][%u] Received length[%u] of requested table[%d]\n", __FUNCTION__, __LINE__, length, t_table);
        }
        else
        {
            DEBUG("[%s][%u] Length[%u] of requested table[%d] is invalid\n", __FUNCTION__, __LINE__, length, t_table);
        }
    }while(false);

    TRACE1("[%s][%u] Exit\n", __FUNCTION__, __LINE__);
    return;
}

bool AnyCasCASServiceImpl::isManagementInstance()
{
    bool retVal = false;

    TRACE1("[%s][%u] Enter\n", __FUNCTION__, __LINE__);

    retVal = ((CAS_USAGE_NULL == m_env.getUsageMode()) && (CAS_USAGE_MANAGEMENT_NONE <  m_env.getUsageManagement()));

    TRACE1("[%s][%u] Exit status[%u]\n", __FUNCTION__, __LINE__, retVal);
    return retVal;
}

bool AnyCasCASServiceImpl::isNoPSIOrNoTuneManagementSession()
{
   bool retVal = false;

   TRACE1("[%s][%u] Enter\n", __FUNCTION__, __LINE__);

    retVal = ((CAS_USAGE_NULL == m_env.getUsageMode()) &&
             ((CAS_USAGE_MANAGEMENT_NO_TUNE == m_env.getUsageManagement()) ||
             (CAS_USAGE_MANAGEMENT_NO_PSI == m_env.getUsageManagement())));

    TRACE1("[%s][%u] Exit status[%u]\n", __FUNCTION__, __LINE__, retVal);
    return retVal;
}

} // namespace libmediaplayer
