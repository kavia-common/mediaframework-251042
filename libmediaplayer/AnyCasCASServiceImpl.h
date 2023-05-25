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

#ifndef _ANY_CAS_INTERFACE_H_
#define _ANY_CAS_INTERFACE_H_

#include <mutex>

#include "CASDataListener.h"
#include "CASManager.h"
#include "CASService.h"
#include "CASHelper.h"
#include "CASStatus.h"
#include "ICasSectionFilter.h"

#define INVALID_PID 0xFFFF

typedef enum
{
    EVENT_NONE         = 0x0,
    PAT_ACQUIRED       = 0x1,
    PMT_ACQUIRED       = 0x2,
    CAT_ACQUIRED       = 0x4,
    ECM_EMM_ACQUIRED   = 0x8,
    PAT_UPDATED        = 0x10,
    PMT_UPDATED        = 0x20,   /* Received the PMT updated notification from Source */
    CAT_UPDATED        = 0x40,
    STREAM_PID_CHANGED = 0x80    /* The stream PIDs are set in the sink and ready for playback */
}SourceAndSinkEvent_t;

using namespace anycas;

namespace libmediaplayer
{
/*Structure to hold PSI tables information*/
struct PSIInfo
{
    PSIInfo()
    {
        pat.clear();pmt.clear();cat.clear();
    }
    std::vector<uint8_t> pat;
    std::vector<uint8_t> pmt;
    std::vector<uint8_t> cat;
};

struct ActivePIDs
{
    ~ActivePIDs()
    {
        video = INVALID_PID;
        audio = INVALID_PID;
    }
    uint16_t video = INVALID_PID;
    uint16_t audio = INVALID_PID;
};

/**
 * @brief    This class handles the Interface implementation for QAM source & MP sink.
 *           All the source and sink dependent functionalities are part of this class.
 *
 * @details  An AnyCASInterface instance provides access to the following functionality
 *                - to perform section-filter specific operations that a CAS solution relies upon.
 *                - to return PAT, PMT and CAT section data
 *                - to control key-slot functionality associated with Secure Media Path
 *                - to return the currently selected Audio & Video pids
 *           While serveral types of broadcast sources may be in use in a given deployment, this
 *           implementation currently only supports QAM Source. If additional type of sources are
 *           to be integrated with the AnyCAS Service, this implementation will have to be modified
 *           accordingly to access the above functionality from the newly added sources and sinks.
 */
class AnyCASInterface : public ICasSectionFilter , public ICasPipeline
{
public:
    AnyCASInterface() = delete;

    AnyCASInterface(
                void* t_source,
                void* t_sink);

    /**
     * @brief     This method creates/sets section filter with provided parameters.
     * @details   None
     *
     * @parm[in]  t_pid     pid detail required for setting the filter
     * @parm[in]  t_param   section filter parameters
     * @parm[out] t_pHandle section filter handle
     *
     * @return    ICasFilterStatus_NoError Always returns success.
     */
    ICasFilterStatus create(
                      uint16_t         t_pid,
                      ICasFilterParam& t_param,
                      ICasHandle**     t_pHandle) override;

    /**
     * @brief     This method starts the section filter.
     * @details   None
     *
     * @parm[in]  t_handle section filter handle
     * @parm[out] None
     *
     * @return   ICasFilterStatus_NoError Always returns success.
     */
    ICasFilterStatus start(ICasHandle* t_handle) override;

    /**
     * @brief     This method pauses the section filter if the CAS Session
     *            is currently not running.
     * @details   None
     *
     * @parm[in]  t_isRunning denotes whether CASSession is in running state
     *                        isRunning = false, pause the filter
     * @parm[in]  t_handle    section filter handle
     * @parm[out] None
     *
     * @return   ICasFilterStatus_NoError Always returns success.
     */
    ICasFilterStatus setState(
                     bool        t_isRunning,
                     ICasHandle* t_handle) override;

    /**
     * @brief     This method destroys the section filter.
     * @details   None
     *
     * @parm[in]  t_handle holds section filter handle
     * @parm[out] None
     *
     * @return   ICasFilterStatus_NoError Always returns success.
     */
    ICasFilterStatus destroy(ICasHandle* t_handle) override;

    /**
     * @brief     This method sets the KeySlot for the provided PID.
     * @details   None
     *
     * @parm[in]  t_pid  PID to which the key slot should be linked.
     * @parm[in]  t_data data which has keyHandle details.
     * @parm[out] None
     *
     * @return    RMF_RESULT_SUCCESS if success
     *            RMF_RESULT_FAILURE if fails to set the keyslot.
     */
    uint32_t setKeySlot(
             uint16_t             t_pid,
             std::vector<uint8_t> t_data) override;

    /**
     * @brief     This method deletes the KeySlot for the provided PID.
     * @details   None
     *
     * @parm[in]  t_pid PID from which the key slot should be unlinked.
     * @parm[out] None
     *
     * @return    RMF_RESULT_SUCCESS if success
     *            RMF_RESULT_FAILURE if fails to delete the keyslot.
     */
    uint32_t deleteKeySlot(uint16_t t_pid) override;

    /**
     * @brief    This method unmutes Audio.
     * @details  None
     *
     * @parm[in] None
     *
     * @return   None
     */
    void unmuteAudio() override;

    /**
     * @brief     This method is to process the notification from source/sink.
     * @details   Important notification are regarding PAT, PMT, CAT, ECM & EMM
     *            data acquisition.
     *
     * @parm[in]  t_payload event payload information
     * @parm[out] t_event   event received from source/sink connverted to generic
     *                      event for AnyCasCASServiceImpl to process.
     *
     * @return    None
     */
    void processEvent(
         notification_payload* t_payload,
         SourceAndSinkEvent_t& t_event);

    /**
     * @brief     This method gets the PAT section table.
     * @details   None
     *
     * @parm[in]  None
     * @parm[out] t_buf vector to be filled with PAT section table.
     *
     * @return    returns the length of PAT information
     */
    uint32_t getPATBuffer(std::vector<uint8_t>& t_buffer);

    /**
     * @brief     This method gets the PMT section table.
     * @details   None
     *
     * @parm[in]  None
     * @parm[out] t_buf vector to be filled with PMT section table.
     *
     * @return    returns the length of PMT information
     */
    uint32_t getPMTBuffer(std::vector<uint8_t>& t_buffer);

    /**
     * @brief     This method gets the CAT section table.
     * @details   None
     *
     * @parm[in]  None
     * @parm[out] t_buf vector to be filled with CAT section table.
     *
     * @return    returns the length of CAT information
     */
    uint32_t getCATBuffer(std::vector<uint8_t>& t_buffer);

    /**
     * @brief     This method gets EMM/ECM  section data.
     * @details   None
     *
     * @parm[in]  None
     * @parm[out] t_filterId ID of section filter.
     * @parm[out] t_sectionData vector to be filled with EMM/ECM data.
     *
     * @return    returns the length of sectionData information
     */
    uint32_t getSectionData(
             uint32_t*              t_filterId,
             std::vector<uint8_t>&  t_sectionData);

    /**
     * @brief    This method returns the active Audio & Video pids in the pipeline which
     *           is used by the CAS Service to start or stop descrambling.
     * @details  None.
     *
     * @parm[in] t_pids pid details to start/stop a decrypt session.
     *
     * @return   None
     */
    void getActivePids(ActivePIDs& t_pids);

private:
    RMFMediaSourceBase* m_source_element; //Media source element instance.
    RMFMediaSinkBase*   m_sink_element;   //Media Sink element instance.

};

/**
 * @brief   This class handles the listeners to be registered with CASHelper of AnyCAS.
 *
 * @details None
 */
class AnyCASListener : public CASDataListener , public CASStatusInform
{
public:
    AnyCASListener() = delete;

    AnyCASListener(
            event_callback t_casDataCB,
            event_callback t_errorStatusCB,
            void*          t_userData);

    /**
     * @brief     This API is invoked by CAS plugin when it requires to sends the CAS Status
     * @details   The received status is provided to the upper layer through m_errorStatusCB.
     *            The owner/provider of the callback is expected to take a copy of the
     *            payload before returning from callback.
     * @param[in] t_status CAS Status which contains the status, errorno and message
     */
    void informStatus(const CASStatus& t_status) override;

    /**
     * @brief     This API is invoked by CAS plugin when it requires to send data requested by
     *            application/player.
     * @details   The received data is provided to the upper layer through m_casDataCB.
     *            The owner/provider of the callback is expected to take a copy of the
     *            payload before returning from callback.
     * @param[in] t_data data to be sent back asynchronously
     */
    void casPublicData(const std::vector<uint8_t>& t_data) override;

    /**
     * @brief     API to set the call backs required by the listener
     *
     * @details   This API is mainly required to reset the call backs to nullptr while
     *            stopping the cas service. This can be used if the owner of the player
     *            instance wishes to change the callback during an active playback.
     * @param[in] t_casDataCB     - cas data status callback
     * @param[in] t_errorStatusCB - error status callback
     * @param[in] t_userData      - user data to be sent back while calling the callback
     */
    void setListeners(
             event_callback t_casDataCB,
             event_callback t_errorStatusCB,
             void*          t_userData);

private:
    event_callback m_casDataCB = nullptr;      /* Callback to pass messages.*/
    event_callback m_errorStatusCB = nullptr; /* Callback to notify cas status and errors.*/
    void*          m_userData = nullptr;      /* User data to be sent back while calling the callback.*/
    std::mutex     m_listnerMutex;            /* Mutex to handle synchronization between anycas and player.*/
};



/**
 * @brief      This class extends the CASService class to provide AnyCAS functionality based on the OCDM I/F.
 *
 * @details    An AnyCasCASServiceImpl instance provides a generic framework where CAS solution providers
 *             (ie CAS Vendors) can enable their CAS functionality through an instance of this class by implementing
 *             a CAS specific OCDM plugin.
 *             Each media player instance uses an instance of this class to access the required CAS functionality.
 *             An instance of this class in turn accesses the appropriate CAS solution through the use of CAS
 *             Specific Helper Classes to access their corresponding OCDM plugin.
 *
 *             An instance of the AnyCasCASServiceImpl class relies on an AnyCASInterface instance to access
 *             various functionalities provided by the underlying broadcast source and sink.
 *
 *             Note that in an actual STB implementation only a single CAS Solution (e.g. Nagra CCL) is used on the STB.
 */
class AnyCasCASServiceImpl : public CASService, public std::enable_shared_from_this<AnyCasCASServiceImpl>
{
public:
    AnyCasCASServiceImpl() = delete;

    /**
     * @brief    This constructor provides service information based on serviceDescriptor
                 for which the Management instance has to be created
     *
     * @details  None
     *
     * @parm[in] t_serviceDescriptor holds the descriptor for which the management session has be to created.
     *           Eg: live session = {"mediaurl": "ocap://0xc8","mode": "MODE_LIVE","manage": "MANAGE_NONE"}
     *	             management session = {"mediaurl": "ocap://0xc8","mode": "MODE_NONE","manage": "MANAGE_NO_TUNER",
     *                                     "casinitdata":"<CAS specific init data>","casocdmid": "com.nagra.cas"}
     *
     * @parm[out] None
     *
     * @return    None
     */

    AnyCasCASServiceImpl(const std::string t_serviceDescriptor);

    virtual ~AnyCasCASServiceImpl();
    /**
     * @brief     This method is to initialize the CAS Service
     * @details   This method is to create CAS instance for a no-tune management session.This method
     *            will be doing some sort of PSI parsing (with or without the tuner)
     *            and create the required CAS interface.
     *
     * @parm[in]  t_source holds the handle to the source element of the media pipeline
     * @parm[in]  t_sink   holds the handle to the sink element of the media pipeline
     * @parm[out] None
     *
     * @return    TRUE when initialization is success
     *            FALSE when initialization failed
     */
    bool initializeCasService(
         void* t_source,
         void* t_sink) override;

    /**
     * @brief     This method is to start the CAS service
     * @details   None
     *
     * @parm[in]  None
     * @parm[out] None
     *
     * @return    TRUE when success
     *            FALSE when failed
     */
    bool startCasService() override;

    /**
     * @brief     This method is to stop the CAS service
     * @details   This method will call AnyCasInterface to stop the CAS service.
     *
     * @parm[in]  None
     * @parm[out] None
     *
     * @return    TRUE on success
     *            FALSE on failure
     */
    bool stopCasService() override;

    /**
     * @brief     This method is to process the event payload and do the required CAS
     *            handling based on the received event
     * @details   The events from source and the sink element is expected to be passed
     *            to this API by the mediaplayer
     *
     * @parm[in]  t_payload carries event notification related information
     * @parm[out] None
     *
     * @return    None
     */
    void processEvent(notification_payload* t_payload) override;

    /**
     * @brief     This method registers callbacks to return status and error information
     *            generated by the CAS Service.
     * @details   None
     *
     * @parm[in]  t_casDataCB     holds status of the event
     * @parm[in]  t_errorStatusCB holds event callback errors
     * @parm[in]  t_userData      holds event data
     * @parm[out] None
     *
     * @return    None
     */
    void registerCallbacks(
         event_callback t_casDataCB = nullptr,
         event_callback t_errorStatusCB = nullptr,
         void*          t_userData = nullptr) override;

    /**
     * @brief     This method is used to request for CAS specific data.
     * @details   This method is typically used by an application/player to communicate
     *            directly with the underlying CAS Service.
     *
     * @parm[in]  t_data holds CAS data
     * @parm[out] None
     *
     * @return    None
     */
    void sendCASData(const std::string& t_data);

private:

    /**
     * @brief     This method is to know whether PSI data is acquired or not
     * @details   None
     *
     * @parm[in]  None
     * @parm[out] None
     *
     * @return    TRUE when PSI data is ready
     *            FALSE when pSI data is not ready
     */
    bool psiReady();

    /**
     *  @brief     This method is to initialize the CAS Serivce includes casManager and casHelper
     *
     *  @parm[in]  psiInfo it is more of PAT, PMT, CAT
     *  @parm[out] None
     *
     *  @return    TRUE on success
     *             FALSE on failure
     */
    bool create(PSIInfo* t_psiInfo);

    /**
     * @brief     This method is to provide start and stop pids information to the descrambler
     * @details   This method will provide pids information to the descrambler
     *            to get the corresponding ECM for descrambling.
     *
     * @parm[in]  t_startPids pid details to start/stop a decrypt session
     * @parm[in]  t_stopPids  pid details to start/stop a decrypt session
     * @parm[out] None
     *
     * @return    TRUE on success
     *            FALSE on failure
     */
    bool startStopDecrypt(
         const std::vector<uint16_t>& t_startPids,
         const std::vector<uint16_t>& t_stopPids);

    /**
     *  @brief     This method is to parse json string and to set CAS environment structure values
     *  @details   None
     *
     *  @parm[in]  t_params holds json string
     *  @parm[out] None
     *
     *  @return    TRUE on success
     *             FALSE on failure
     */
     bool parseSessionEnvironment(const std::string& t_params);

    /**
     *  @brief     This method is to pass ECM/EMM section data from the underlying broadcast
     *             source to the CAS.
     *  @details   None
     *
     *  @parm[in]  None
     *  @parm[out] None
     *
     *  @return    None
     */
    void processSectionData();

    /**
     *  @brief     This method is to pass updated PAT, PMT & CAT from the underlying broadcast
     *             source to the CAS.
     *  @details   None
     *
     *  @parm[in]  t_table tells which table need to be updated to CAS
     *  @parm[out] None
     *
     *  @return    None
     */
    void sendPSIUpdate(SourceAndSinkEvent_t t_table);

    /**
     *  @brief     This method checks if this AnyCasCASServiceImpl instance is a management instance.
     *  @details   This instance is typically created by an UI Application to communicate directly with
     *             the underlying CAS OCM Plugin to perform various management operations. The AnyCas
     *             CAS Service supports only a single instance as a Management instance. Depending on
     *             the functionality providied by the underlying CAS OCDM plugin, such instance may
     *             optionally use a tuner.
     *
     *  @parm[in]  None
     *  @parm[out] None
     *
     *  @return    TRUE on success
     *             FALSE on failure
     */
    bool isManagementInstance();

    /**
     *  @brief     This method is to find the current session is management session
     *             without PSI and tune requrest or not
     *  @details   None
     *
     *  @parm[in]  None
     *  @parm[out] None
     *
     *  @return    TRUE on success
     *             FALSE on failure
     */
    bool isNoPSIOrNoTuneManagementSession();

    std::shared_ptr<CASManager>                m_casManager;           /* Instance of AnyCAS CASManagerImpl */
    std::shared_ptr<CASHelper>                 m_casHelper;            /* Instance of AnyCAS CASHelperImpl of a CAS */
    AnyCASListener*                            m_casListeners;         /* Listener to register with CASHelperImpl */
    AnyCASInterface*                           m_casInterfaces;        /* Instance to interface source/sink with AnyCAS */
    CASEnvironment                             m_env;                  /* Holds data parsed from CASService::m_serviceDescriptor */
    std::string                                m_casOcdmId;            /* Holds OcdmId of the CAS system */
    uint32_t                                   m_psiStatus;            /* Represents PSI status of current service */
    bool                                       m_isCasServiceStarted;  /* Represents whether the CAS Service is started or not */
    std::mutex                                 m_anyCasMutex;          /* Mutex to handle synchronization between AnyCAS and player */
    static std::weak_ptr<AnyCasCASServiceImpl> m_casManagementSession; /* Instance to management session */
    ActivePIDs                                 m_activePids;           /* Stores the active pids set in the media pipeline */

};

}
#endif //_ANY_CAS_INTERFACE_H_
