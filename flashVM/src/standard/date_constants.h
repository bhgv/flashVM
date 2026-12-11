/* FlashVM: semantic bounds shared by Date argument projection and time clipping. */
#ifndef FVM_STANDARD_DATE_CONSTANTS_H
#define FVM_STANDARD_DATE_CONSTANTS_H
/* Native Date methods project at most the seven calendar component operands. */
#define FVM_DATE_ARGUMENT_LIMIT 7
/* Largest timestamp magnitude accepted by the current calendar engine, in milliseconds. */
#define FVM_DATE_TIME_CLIP_LIMIT 8640000000000000.0
#define FVM_DATE_WORKING_YEAR_LIMIT 1000000 /* Protect integral conversion of normalized years. */
#define FVM_DATE_MS_PER_SECOND 1000 /* Milliseconds per second. */
#define FVM_DATE_MS_PER_MINUTE 60000 /* Milliseconds per minute. */
#define FVM_DATE_MS_PER_HOUR 3600000 /* Milliseconds per hour. */
#define FVM_DATE_MS_PER_DAY 86400000 /* Milliseconds per day. */
#define FVM_DATE_LEGACY_YEAR_CEILING 100 /* Component years below this threshold use the legacy base. */
#define FVM_DATE_LEGACY_YEAR_BASE 1900 /* Base year for the short component and string forms. */
#endif
