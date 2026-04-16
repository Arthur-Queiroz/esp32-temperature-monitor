import { Body, Controller, Get, Post } from '@nestjs/common';
import { TemperatureService } from './temperature.service';

@Controller('temperature')
export class TemperatureController {
  constructor(private readonly temperatureService: TemperatureService) {}

  @Post()
  create(@Body() body: { value: number; boardId: string }) {
    return this.temperatureService.create(body.value, body.boardId);
  }

  @Get()
  findAll() {
    return this.temperatureService.findAll();
  }

  @Get('latest')
  findLatest() {
    return this.temperatureService.findLatest();
  }
}
