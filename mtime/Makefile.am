#
# @file Makefile.am
#
# @copyright Copyright  (C)  2013 Moritz Hanke <hanke@dkrz.de>
#                                 Rene Redler <rene.redler@mpimet.mpg.de>
#                                 Teresa Holfeld <teresa.holfeld@zmaw.de>
#                                 Thomas Jahns <jahns@dkrz.de>
#
# @version 1.0
# @author Moritz Hanke <hanke@dkrz.de>
#         Rene Redler <rene.redler@mpimet.mpg.de>
#         Teresa Holfeld <teresa.holfeld@zmaw.de>
#         Thomas Jahns <jahns@dkrz.de>
#
# Keywords:
# Maintainer: Moritz Hanke <hanke@dkrz.de>
#             Rene Redler <rene.redler@mpimet.mpg.de>
#             Teresa Holfeld <teresa.holfeld@zmaw.de>
#             Thomas Jahns <jahns@dkrz.de>
# URL: https://doc.redmine.dkrz.de/YAC/html/index.html
#
# This file is part of YAC.
#
# YAC is free software: you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation, either version 3 of the License, or
# (at your option) any later version.
#
# YAC is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with YAC.  If not, see <http://www.gnu.org/licenses/gpl.txt>.
#

lib_LIBRARIES = libmtime.a

libmtime_a_SOURCES = 					           \
        include/mtime_calendar360day.h                            \
        include/mtime_calendar365day.h                            \
        include/mtime_calendarGregorian.h                         \
        include/mtime_calendar.h                                  \
        include/mtime_date.h                                      \
        include/mtime_datetime.h                                  \
        include/mtime_eventHandling.h                             \
        include/mtime_eventList.h                                 \
        include/mtime_iso8601.h                                   \
        include/mtime_julianDay.h                                 \
        include/mtime_timedelta.h                                 \
        include/mtime_time.h                                      \
        src/mtime_calendar360day.c                                \
        src/mtime_calendar365day.c                                \
        src/mtime_calendar.c                                      \
        src/mtime_calendarGregorian.c                             \
        src/mtime_date.c                                          \
        src/mtime_datetime.c                                      \
        src/mtime_eventHandling.c                                 \
        src/mtime_eventList.c                                     \
        src/mtime_iso8601.c                                       \
        src/mtime_julianDay.c                                     \
        src/mtime_time.c                                          \
        src/mtime_timedelta.c

AM_CPPFLAGS = -I$(top_srcdir)/mtime/include
