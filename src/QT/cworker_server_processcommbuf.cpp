#include "cworker_server_processcommbuf.h"
#include <QtDebug>

CWorker_Server_ProcessCommbuf::CWorker_Server_ProcessCommbuf(CQueue* queue)
{
    m_Queue = queue;
    Init();
}

CWorker_Server_ProcessCommbuf::~CWorker_Server_ProcessCommbuf()
{

}

/*
    slots
*/
void CWorker_Server_ProcessCommbuf::onStartProcessCommbuf()
{
    if(m_pTimer_ProcessCommbuf){
        m_pTimer_ProcessCommbuf->start(10);
    }
}

void CWorker_Server_ProcessCommbuf::onStopProcessCommbuf()
{
    if(m_pTimer_ProcessCommbuf){
        m_pTimer_ProcessCommbuf->stop();
    }

    QThread::currentThread()->quit();  // 여기서 thread 종료
}

void CWorker_Server_ProcessCommbuf::onTimer_ProcessCommbuf()
{
    ProcessCommbuf();
}

/*
    methods
*/
void CWorker_Server_ProcessCommbuf::Init()
{
    memset(m_TempBuf, 0, sizeof(m_TempBuf));
    memset(m_ByteStuffingBuf, 0, sizeof(m_ByteStuffingBuf));
    m_pTimer_ProcessCommbuf = new QTimer(this);
    connect(m_pTimer_ProcessCommbuf, &QTimer::timeout, this, &CWorker_Server_ProcessCommbuf::onTimer_ProcessCommbuf);
}

void CWorker_Server_ProcessCommbuf::ProcessCommbuf()
{
    uint16_t bufsize = m_Queue->GetDataLength();

    // 버퍼에 데이터가 없는 경우
    if(!bufsize) return;

    uint16_t start_bit_count = 0;
    uint16_t stop_bit_count = 0;
    uint16_t start_bit_index = 0;
    uint16_t stop_bit_index = 0;
    uint16_t index = 0;
    uint16_t index_bytestuffing = 0;
    uint16_t index_message = 0;
    uint16_t index_crc = 0;
    uint16_t framesize = 0;
    uint16_t messagesize = 0;

    // 버퍼 메모리 초기화
    memset(m_TempBuf, 0, bufsize * sizeof(uint8_t));
    //memset(m_TempBuf, 0, MAXBUFSIZE * sizeof(uint8_t));

    // 버퍼 메모리에 메모리 복사 및 Start, Stop 비트 조사
    index = m_Queue->GetTail();
    for(int i = 0; i < bufsize; i++)
    {
        m_TempBuf[i] = m_Queue->GetData(index++);
        if(m_TempBuf[i] == HDLC_START_BIT)
        {
            start_bit_count++;
            start_bit_index = i;
            break;
        }

        m_Queue->Delete(1);
        index &= (MAXBUFSIZE - 1);
    }

    // start_bit_count < 1 이면 무시
    if(start_bit_count < 1) return;

    for(int i = start_bit_index + 1; i < bufsize; i++)
    {
        m_TempBuf[i] = m_Queue->GetData(index++);
        if(m_TempBuf[i] == HDLC_STOP_BIT)
        {
            stop_bit_count++;
            stop_bit_index = i;
            break;
        }
        else if(m_TempBuf[i] == HDLC_START_BIT)
        {
            m_Queue->Delete((uint16_t)(i - start_bit_index));
            break;
        }

        index &= (MAXBUFSIZE - 1);
    }

    // stop_bit_count < 1이면 무시
    if(stop_bit_count < 1) return;

    // Data ByteStuffing
    framesize = stop_bit_index - start_bit_index + 1;

    memset(m_ByteStuffingBuf, 0, framesize);

    index = start_bit_index + 1;

    m_ByteStuffingBuf[index_bytestuffing++] = m_TempBuf[start_bit_index];
    for(int i = 0; i < framesize - 2; i++)
    {
        if(m_TempBuf[index + i] == 0x7D)
            m_ByteStuffingBuf[index_bytestuffing++] = (m_TempBuf[index + (++i)] ^ HDLC_BYTE_STUFFING);
        else
            m_ByteStuffingBuf[index_bytestuffing++] = m_TempBuf[index + i];
    }
    m_ByteStuffingBuf[index_bytestuffing++] = m_TempBuf[stop_bit_index];

    // Frame 구조체에 메모리 복사
    // Start
    m_STC_Comm_RecvData.Frame.Start = m_ByteStuffingBuf[0];

    // Message
    messagesize = index_bytestuffing - 4 > FRAME_MAXBUFSIZE ? FRAME_MAXBUFSIZE + 1 : index_bytestuffing - 3;
    memset(m_STC_Comm_RecvData.Frame.Message, 0, sizeof(uint8_t) * messagesize);
    for(uint16_t i = 1; i < messagesize; i++)
    {
        m_STC_Comm_RecvData.Frame.Message[index_message++] = m_ByteStuffingBuf[i];
    }

    // Crc
    for(uint16_t i = index_bytestuffing - 3; i < index_bytestuffing - 1; i++)
    {
        m_STC_Comm_RecvData.Frame.Crc[index_crc++] = m_ByteStuffingBuf[i];
    }

    // Stop
    m_STC_Comm_RecvData.Frame.Stop = m_ByteStuffingBuf[index_bytestuffing - 1];

    // Crc Check
    uint16_t crc_recv = 0, crc_calc = 0;
    memcpy_s(&crc_recv, sizeof(uint16_t), m_STC_Comm_RecvData.Frame.Crc, sizeof(uint16_t));
    crc_calc = CalCRC((uint8_t*)m_STC_Comm_RecvData.Frame.Message, index_message, CRC_SEED);

    if(crc_calc == crc_recv)
    {
        emit RecvData(m_STC_Comm_RecvData);
    }

    m_Queue->Delete((uint16_t)framesize);
}

uint16_t CWorker_Server_ProcessCommbuf::CalCRC(UINT8 *cBuf, UINT16 nLen, UINT16 nSeed)
{
    UINT16 i, nRet = nSeed;

    for (i=0; i<nLen; i++)
        nRet = (nRet << 8) ^ CRC_TABLE[((nRet >>8) & 0xff) ^ cBuf[i]];

    return nRet;
}
