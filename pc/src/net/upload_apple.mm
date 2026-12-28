#include "cr/net/http.hpp"

#import <Foundation/Foundation.h>

@interface CRUploadDelegate : NSObject <NSURLSessionDataDelegate>
@property(nonatomic, assign) const cr::net::Progress *progress;
@property(nonatomic, strong) NSMutableData *answer;
@property(nonatomic, strong) NSError *failure;
@property(nonatomic, assign) NSInteger status;
@property(nonatomic, strong) dispatch_semaphore_t finished;
@end

@implementation CRUploadDelegate

- (void)URLSession:(NSURLSession *)session
                    task:(NSURLSessionTask *)task
         didSendBodyData:(int64_t)bytesSent
          totalBytesSent:(int64_t)totalBytesSent
totalBytesExpectedToSend:(int64_t)totalBytesExpectedToSend {
    const cr::net::Progress &progress = *self.progress;
    if (progress && !progress(static_cast<std::uint64_t>(totalBytesSent), static_cast<std::uint64_t>(totalBytesExpectedToSend)))
        [task cancel];
}

- (void)URLSession:(NSURLSession *)session dataTask:(NSURLSessionDataTask *)task didReceiveData:(NSData *)data {
    [self.answer appendData:data];
}

- (void)URLSession:(NSURLSession *)session task:(NSURLSessionTask *)task didCompleteWithError:(NSError *)error {
    self.failure = error;
    if ([task.response isKindOfClass:[NSHTTPURLResponse class]])
        self.status = [(NSHTTPURLResponse *)task.response statusCode];
    dispatch_semaphore_signal(self.finished);
}

@end

namespace cr::net {
    namespace {
        constexpr NSTimeInterval requestTimeoutSeconds = 30;
        constexpr NSTimeInterval uploadTimeoutSeconds = 600;
    }

    bool canUpload() {
        return true;
    }

    Response upload(const std::string &url, const std::string &contentType, const std::string &body, const Progress &progress) {
        @autoreleasepool {
            CRUploadDelegate *delegate = [[CRUploadDelegate alloc] init];
            delegate.progress = &progress;
            delegate.answer = [NSMutableData data];
            delegate.finished = dispatch_semaphore_create(0);

            NSURLSessionConfiguration *configuration = [NSURLSessionConfiguration ephemeralSessionConfiguration];
            configuration.timeoutIntervalForRequest = requestTimeoutSeconds;
            configuration.timeoutIntervalForResource = uploadTimeoutSeconds;
            NSURLSession *session = [NSURLSession sessionWithConfiguration:configuration delegate:delegate delegateQueue:nil];

            NSMutableURLRequest *request = [NSMutableURLRequest requestWithURL:[NSURL URLWithString:@(url.c_str())]];
            request.HTTPMethod = @"POST";
            [request setValue:@(contentType.c_str()) forHTTPHeaderField:@"Content-Type"];
            [request setValue:@"CourageReborn" forHTTPHeaderField:@"User-Agent"];
            NSData *data = [NSData dataWithBytesNoCopy:const_cast<char *>(body.data()) length:body.size() freeWhenDone:NO];

            [[session uploadTaskWithRequest:request fromData:data] resume];
            dispatch_semaphore_wait(delegate.finished, DISPATCH_TIME_FOREVER);
            [session finishTasksAndInvalidate];

            Response response;
            response.status = static_cast<int>(delegate.status);
            response.body.assign(static_cast<const char *>(delegate.answer.bytes), delegate.answer.length);
            if (delegate.failure)
                response.error = delegate.failure.localizedDescription.UTF8String;
            return response;
        }
    }
}
