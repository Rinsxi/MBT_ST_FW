
//  Machine configuration defines
#if defined(MODEL_RCP1) || defined(MODEL_RCP2) || defined(MODEL_RCP3)
  #define MODEL_RCPX
#endif

#if defined(MODEL_RCL1)
  #define MODEL_STR "Model RC-L1"
#elif defined(MODEL_RCP1)
  #define MODEL_STR "MODEL RC-P1"
#elif defined(MODEL_RCP2)
  #define MODEL_STR "MODEL RC-P2"
#elif defined(MODEL_RCP3)
  #define MODEL_STR "MODEL RC-P3"
#else
  #
  
