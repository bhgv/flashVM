// Copyright (c) 2026 bhgv
// EN: Compare Video instance bounds and decoded-frame properties in SWF 9.
// RU: Проверить габариты экземпляра Video и свойства декодированного кадра в SWF 9.
package demo
{
    import flash.display.MovieClip;
    import flash.media.Video;


    public class VideoSizingMovie extends MovieClip
    {
        // EN: Exercise both writes to fixed video properties and changes to display dimensions.
        // RU: Проверить запись в свойства видео и изменение габаритов объекта сцены.
        public function VideoSizingMovie()
        {
            var video:Video = new Video(0, 0);
            video.width = 100;
            video.height = 50;
            trace("bounds", video.width, video.height, video.videoWidth, video.videoHeight);
            var view:Object = video;
            try
            {
                view.videoWidth = 999;
                trace("width accepted");
            }
            catch (widthError:Error)
            {
                trace("width error", widthError.errorID);
            }
            try
            {
                view["videoHeight"] = 999;
                trace("height accepted");
            }
            catch (heightError:Error)
            {
                trace("height error", heightError.errorID);
            }
            video.width = -1;
            video.height = NaN;
            trace("invalid ignored", video.width, video.height);
            video.width = 0;
            video.height = 0;
            trace("zero", video.width, video.height);
            video.width = 320;
            video.height = 240;
            trace("restored", video.width, video.height, video.videoWidth, video.videoHeight);
        }
    }
}
