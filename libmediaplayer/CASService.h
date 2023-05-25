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

#ifndef _CAS_SERVICE_H_
#define _CAS_SERVICE_H_

#include "libmediaplayer.h"

namespace libmediaplayer
{

/**
 * @brief    This is the base class which each CAS type has to implement to support/enable
 *           its functionalities to work with mediaplayer.
 * @details  In absence of any CAS type, the dummy implementation will be used. Any future
 *           additions to this class shall ensure that no CAS type specific handling is
 *           introduced to keep this a generic class.
 */
class CASService
{
public:
    CASService() = delete;

    CASService(const std::string t_serviceDescriptor):m_serviceDescriptor(t_serviceDescriptor)
    {
        m_serviceUri = m_serviceDescriptor;
    }
    virtual ~CASService(){}

    /**
     * @brief     This method is to initialize the CAS Service
     * @details   This method is to create CAS instance for a no-tune management session
     *
     * @parm[in]  t_source  holds the handle to the source element of the media pipeline
     * @parm[in]  t_sink    holds the handle to the sink element of the media pipeline
     * @parm[out] None
     *
     * @return    TRUE when initialization is success
     *            FALSE when initialization failed
     */
    virtual bool initializeCasService(
                 void* t_source,
                 void* t_sink)
    {
        return true;
    }

    /**
     * @brief     This method is to terminate the CAS service
     * @details   None
     *
     * @parm[in]  None
     * @parm[out] None
     *
     * @return    None
     */
    virtual void terminateCasService()
    {
        return;
    }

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
    virtual bool startCasService()
    {
        return true;
    }

    /**
     * @brief     This method is to stop the CAS service
     * @details   None
     *
     * @parm[in]  None
     * @parm[out] None
     *
     * @return    TRUE when success
     *            FALSE when failed
     */
    virtual bool stopCasService()
    {
        return true;
    }

    /**
     * @brief     This method is to process the event payload and do the required CAS
     *            handling based on the received event
     * @details   The events from source and the sink element is expected to be passed
     *            to this API by the mediaplayer
     *
     * @parm[in]  payload carries event notification related information
     * @parm[out] None
     *
     * @return    None
     */
    virtual void processEvent(notification_payload* t_payload)
    {
        return;
    }

    /**
     * @brief     This method is to get callbacks provided by the modules above
     *            mediaplayer
     * @details   None
     *
     * @parm[in]  t_casDataCB     holds status of the event
     * @parm[in]  t_errorStatusCB holds event callback errors
     * @parm[in]  t_userData      holds event data
     * @parm[out] None
     *
     * @return    None
     */
    virtual void registerCallbacks(
                 event_callback t_casDataCB = nullptr,
                 event_callback t_errorStatusCB = nullptr,
                 void*          t_userData = nullptr)
    {
        return;
    }

    /**
     * @brief     This method is to get only service URI from the service descriptor
     * @details   The service descriptor provided through the contructor can hold additional
     *            info that are required by a CAS type. This API is expected to provide only
     *            the service URI Eg: "ocap://0x2001" after removing those extra information
     *            if any was provided.
     *
     * @parm[in]  None
     * @parm[out] None
     *
     * @return    Actual service URI
     */
    virtual std::string getServiceUri()
    {
        return m_serviceUri;
    }

protected:
    std::string m_serviceUri;         /* Holds olny the serivce URI */
    std::string m_serviceDescriptor; /* Can includes other service parameters required by CAS */
};


}// namespace libmediaplayer

#endif /* _CAS_SERVICE_H_ */
